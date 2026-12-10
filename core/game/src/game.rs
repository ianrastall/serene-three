use crate::board::{self, Board, CAPACITY, DOT, Origin, Random, Run, Tile};
use crate::powers::Clears;

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct State {
    pub width: u32,
    pub score: u32,
    pub best: u32,
    pub moves: u32,
    pub goal_color: u32,
    pub goal_progress: u32,
    pub goals: u32,
    pub challenge: u32,
    pub challenge_progress: u32,
    pub challenges: u32,
    pub twist: u32,
    pub skipped: u32,
    pub next_double: u32,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Frame {
    pub state: State,
    pub tiles: [Tile; CAPACITY],
    pub clearing: [u8; CAPACITY],
    pub origins: [Origin; CAPACITY],
    pub multiplier: u32,
    pub dot: u32,
    pub longest: u32,
    pub stage: u32,
}

pub struct Game {
    pub board: Board,
    pub state: State,
    pub frames: Vec<Frame>,
    random: Random,
}

const CHALLENGE_TARGETS: [u32; 4] = [3, 3, 1, 1];

impl Game {
    pub fn new(width: usize, seed: u64, best: u32) -> Self {
        let mut random = Random(seed.max(1));
        let mut board = Board::empty(width);
        let state = State {
            width: width as u32,
            best,
            goal_color: u32::from(random.pick_except(6, 0)),
            challenge: random.below(4) as u32,
            ..State::default()
        };
        board.shuffle(0, &mut random);
        Self {
            board,
            state,
            frames: Vec::new(),
            random,
        }
    }

    pub fn snapshot(&self) -> Frame {
        Frame {
            state: self.state,
            tiles: self.board.cells,
            clearing: [0; CAPACITY],
            origins: std::array::from_fn(|index| self.board.origin(index)),
            multiplier: 1,
            dot: 0,
            longest: 0,
            stage: 0,
        }
    }

    pub fn hint(&mut self) -> Option<(usize, usize)> {
        let pairs = self.board.moves(false);
        if pairs.is_empty() {
            None
        } else {
            Some(pairs[self.random.below(pairs.len())])
        }
    }

    fn advance_twist(&mut self, lock_count: usize) {
        self.state.twist = (self.state.twist + 1) % 4;
        self.state.skipped = if self.state.twist == 1 {
            u32::from(self.random.pick_except(6, self.state.goal_color as u8))
        } else {
            0
        };
        let mut pool: Vec<_> = (0..self.board.count())
            .filter(|&i| self.board.cells[i].kind == 0 && self.board.cells[i].locked == 0)
            .collect();
        for _ in 0..lock_count.min(pool.len()) {
            let index = pool.swap_remove(self.random.below(pool.len()));
            self.board.cells[index].locked = 1;
        }
    }

    fn challenge(&mut self, runs: &[Run], step: u32, groups: usize) {
        let progress = match self.state.challenge {
            0 => runs.iter().filter(|r| r.cells.len() >= 4).count() as u32,
            1 => u32::from(step >= 2),
            2 => u32::from(runs.iter().any(|r| r.cells.len() >= 5)),
            _ => u32::from(step == 1 && groups >= 2),
        };
        self.state.challenge_progress += progress;
        if self.state.challenge_progress >= CHALLENGE_TARGETS[self.state.challenge as usize] {
            self.state.challenge =
                u32::from(self.random.pick_except(4, self.state.challenge as u8 + 1)) - 1;
            self.state.challenge_progress = 0;
            self.state.challenges = self.state.challenges.saturating_add(1);
            self.state.score = self.state.score.saturating_add(100);
        }
    }

    // Stage 1 is a rejected swap, stage 2 is an accepted swap, 3 highlights a clear,
    // 4 shows the refill, and 5 shows a reshuffle. The completed board is always stable.
    pub fn play(&mut self, a: usize, b: usize, goal_target: u32) -> u32 {
        self.frames.clear();
        if !self.board.adjacent(a, b) {
            return 0;
        }
        if self.board.cells[a].locked != 0 || self.board.cells[b].locked != 0 {
            return 2;
        }
        let valid = self.board.valid_move(a, b);
        let combo = self.board.combo(a, b).then_some((a, b));
        self.board.cells.swap(a, b);
        let mut frame = self.snapshot();
        frame.stage = if valid { 2 } else { 1 };
        frame.origins.swap(a, b);
        self.frames.push(frame);
        if !valid {
            self.board.cells.swap(a, b);
            let mut rollback = self.snapshot();
            rollback.stage = 1;
            rollback.origins.swap(a, b);
            self.frames.push(rollback);
            return 0;
        }
        self.state.moves = self.state.moves.saturating_add(1);
        let mut runs = self.board.runs();
        let mut pending_double = false;
        let mut wants_shuffle = false;
        let goals_before = self.state.goals;
        for step in 1_u32..=64 {
            let combo = if step == 1 { combo } else { None };
            if runs.is_empty() && combo.is_none() {
                break;
            }
            let groups = board::groups(&runs);
            self.challenge(&runs, step, groups.len());
            let mut spawns = Vec::new();
            for group in &groups {
                if group.cells.len() < 4 {
                    continue;
                }
                let run = &runs[group.longest];
                let index = if step == 1 && group.cells.contains(&a) {
                    a
                } else if step == 1 && group.cells.contains(&b) {
                    b
                } else {
                    run.cells[(run.cells.len() - 1) / 2]
                };
                let kind = group.special(&runs);
                spawns.push((
                    index,
                    Tile {
                        kind,
                        locked: 0,
                        color: self.board.cells[index].color,
                    },
                ));
            }
            let (clears, power) = Clears::resolve(&self.board, &runs, combo, &mut self.random);
            pending_double |= clears.double;
            wants_shuffle |= clears.reshuffle;
            for &index in &clears.cells {
                let (r, c) = self.board.position(index);
                for (dr, dc) in [(0, 0), (0, 1), (0, -1), (1, 0), (-1, 0)] {
                    if let Some(neighbor) = self.board.index(r + dr, c + dc) {
                        self.board.cells[neighbor].locked = 0;
                    }
                }
            }
            let multiplier = 1 << (step - 1).min(5);
            let double = if step == 1 {
                std::mem::take(&mut self.state.next_double) + 1
            } else {
                1
            };
            let points = groups.iter().map(|group| group.points(&runs)).sum::<u32>() + power * 10;
            self.state.score = self
                .state
                .score
                .saturating_add(points * double * multiplier);
            self.state.best = self.state.best.max(self.state.score);
            let goal_hits = clears
                .cells
                .iter()
                .filter(|&&index| u32::from(self.board.cells[index].color) == self.state.goal_color)
                .count() as u32;
            self.state.goal_progress += goal_hits * if self.state.twist == 3 { 2 } else { 1 };
            if self.state.goal_progress >= goal_target {
                self.state.goals = self.state.goals.saturating_add(1);
                self.state.goal_progress = 0;
                self.state.goal_color =
                    u32::from(self.random.pick_except(6, self.state.goal_color as u8));
                self.advance_twist(2);
            }

            let mut frame = self.snapshot();
            frame.clearing = clears.mask;
            frame.multiplier = multiplier;
            frame.dot = u32::from(clears.dot);
            frame.longest = runs
                .iter()
                .map(|run| run.cells.len() as u32)
                .max()
                .unwrap_or(0);
            frame.stage = 3;
            self.frames.push(frame);
            for index in clears.cells {
                self.board.cells[index] = Tile::default();
            }
            for (index, tile) in spawns {
                if self.board.cells[index].color == 0 {
                    if tile.kind == DOT && frame.dot == 0 {
                        frame.dot = u32::from(tile.color);
                    }
                    self.board.cells[index] = tile;
                }
            }
            let origins = self.board.fall(
                self.state.twist == 2,
                self.state.skipped as u8,
                &mut self.random,
            );
            let mut refill = self.snapshot();
            refill.stage = 4;
            refill.origins = origins;
            refill.multiplier = multiplier;
            refill.dot = frame.dot;
            refill.longest = frame.longest;
            self.frames.push(refill);
            runs = self.board.runs();
        }
        self.state.next_double |= u32::from(pending_double);
        if self.state.moves.is_multiple_of(10) && self.state.goals == goals_before {
            self.advance_twist(1);
        }
        if wants_shuffle || !runs.is_empty() || self.board.moves(true).is_empty() {
            self.board
                .shuffle(self.state.skipped as u8, &mut self.random);
            let mut frame = self.snapshot();
            frame.stage = 5;
            self.frames.push(frame);
        }
        1
    }

    pub fn save(&self) -> Vec<u8> {
        let mut out = b"STN1".to_vec();
        out.extend(self.random.0.to_le_bytes());
        let s = self.state;
        for n in [
            s.width,
            s.score,
            s.best,
            s.moves,
            s.goal_color,
            s.goal_progress,
            s.goals,
            s.challenge,
            s.challenge_progress,
            s.challenges,
            s.twist,
            s.skipped,
            s.next_double,
        ] {
            out.extend(n.to_le_bytes());
        }
        for tile in &self.board.cells[..self.board.count()] {
            out.extend([tile.color, tile.kind, tile.locked]);
        }
        out
    }

    pub fn load(data: &[u8]) -> Option<Self> {
        const PREFIX: usize = 4 + 8 + 13 * 4;
        if data.len() < PREFIX || &data[..4] != b"STN1" {
            return None;
        }
        let rng = u64::from_le_bytes(data[4..12].try_into().ok()?);
        let mut numbers = [0; 13];
        for (number, bytes) in numbers.iter_mut().zip(data[12..PREFIX].as_chunks::<4>().0) {
            *number = u32::from_le_bytes(*bytes);
        }
        let [
            width,
            score,
            best,
            moves,
            goal_color,
            goal_progress,
            goals,
            challenge,
            challenge_progress,
            challenges,
            twist,
            skipped,
            next_double,
        ] = numbers;
        if rng == 0
            || !matches!(width, 8 | 12)
            || score > best
            || !(1..=6).contains(&goal_color)
            || goal_progress >= 60
            || challenge >= 4
            || challenge_progress >= CHALLENGE_TARGETS[challenge as usize]
            || twist >= 4
            || skipped > 6
            || (twist == 1) != (skipped != 0)
            || next_double > 1
        {
            return None;
        }
        let mut board = Board::empty(width as usize);
        if data.len() != PREFIX + board.count() * 3 {
            return None;
        }
        for (tile, bytes) in board
            .cells
            .iter_mut()
            .zip(data[PREFIX..].as_chunks::<3>().0)
        {
            let [color, kind, locked] = *bytes;
            if !(1..=6).contains(&color) || kind > DOT || locked > 1 || (locked != 0 && kind != 0) {
                return None;
            }
            *tile = Tile {
                color,
                kind,
                locked,
            };
        }
        if !board.runs().is_empty() || board.moves(true).is_empty() {
            return None;
        }
        let state = State {
            width,
            score,
            best,
            moves,
            goal_color,
            goal_progress,
            goals,
            challenge,
            challenge_progress,
            challenges,
            twist,
            skipped,
            next_double,
        };
        Some(Self {
            board,
            state,
            frames: Vec::new(),
            random: Random(rng),
        })
    }
}

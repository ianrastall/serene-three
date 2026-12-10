use crate::board::{BURST, Board, CAPACITY, COLUMN, DOT, PRISM, ROW, Random, Run};

pub struct Clears {
    pub mask: [u8; CAPACITY],
    pub cells: Vec<usize>,
    pub reshuffle: bool,
    pub double: bool,
    pub dot: u8,
}

impl Clears {
    pub fn new() -> Self {
        Self {
            mask: [0; CAPACITY],
            cells: Vec::new(),
            reshuffle: false,
            double: false,
            dot: 0,
        }
    }

    pub fn add(&mut self, board: &Board, index: usize) {
        if self.mask[index] == 0 && board.cells[index].color != 0 {
            self.mask[index] = 1;
            self.cells.push(index);
        }
    }

    fn plus(&mut self, board: &Board, row: i32, col: i32) {
        self.line(board, row, true);
        self.line(board, col, false);
    }

    fn line(&mut self, board: &Board, at: i32, horizontal: bool) {
        for offset in 0..board.width as i32 {
            let (r, c) = if horizontal {
                (at, offset)
            } else {
                (offset, at)
            };
            if let Some(index) = board.index(r, c) {
                self.add(board, index);
            }
        }
    }

    fn square(&mut self, board: &Board, row: i32, col: i32, radius: i32, color: u8) {
        for r in row - radius..=row + radius {
            for c in col - radius..=col + radius {
                if let Some(index) = board.index(r, c)
                    && (color == 0 || board.cells[index].color == color)
                {
                    self.add(board, index);
                }
            }
        }
    }

    fn color(&mut self, board: &Board, color: u8) {
        for index in 0..board.count() {
            if board.cells[index].color == color {
                self.add(board, index);
            }
        }
    }

    fn combo(&mut self, board: &Board, a: usize, b: usize) {
        let (first, second) = (board.cells[b], board.cells[a]);
        let (row, col) = board.position(b);
        match (first.kind, second.kind) {
            (PRISM, PRISM) => {
                for index in 0..board.count() {
                    self.add(board, index);
                }
            }
            (PRISM, _) | (_, PRISM) => {
                self.add(board, a);
                self.add(board, b);
                self.color(
                    board,
                    if first.kind == PRISM {
                        second.color
                    } else {
                        first.color
                    },
                );
            }
            (BURST, BURST) => self.square(board, row, col, 2, 0),
            (BURST, ROW | COLUMN) | (ROW | COLUMN, BURST) => {
                for offset in -1..=1 {
                    self.plus(board, row + offset, col + offset);
                }
            }
            _ => self.plus(board, row, col),
        }
    }

    pub fn resolve(
        board: &Board,
        runs: &[Run],
        combo: Option<(usize, usize)>,
        random: &mut Random,
    ) -> (Self, u32) {
        let mut clears = Self::new();
        for run in runs {
            for &index in &run.cells {
                clears.add(board, index);
            }
        }
        let matched = clears.cells.len();
        if let Some((a, b)) = combo {
            clears.combo(board, a, b);
        }
        let mut current = 0;
        while let Some(&index) = clears.cells.get(current) {
            current += 1;
            if combo.is_some_and(|(a, b)| a == index || b == index) {
                continue;
            }
            let tile = board.cells[index];
            let (row, col) = board.position(index);
            match tile.kind {
                ROW => clears.line(board, row, true),
                COLUMN => clears.line(board, col, false),
                BURST => clears.square(board, row, col, 1, 0),
                PRISM => clears.color(board, tile.color),
                DOT => {
                    if clears.dot == 0 {
                        clears.dot = tile.color;
                    }
                    match tile.color {
                        1 => clears.square(board, row, col, 2, 1),
                        2 => {
                            let mut pool: Vec<_> = (0..board.count())
                                .filter(|&i| clears.mask[i] == 0)
                                .collect();
                            for _ in 0..pool.len().min(10) {
                                let next = pool.swap_remove(random.below(pool.len()));
                                clears.add(board, next);
                            }
                        }
                        3 => clears.reshuffle = true,
                        4 => clears.double = true,
                        5 => clears.line(board, row, true),
                        6 => clears.line(board, col, false),
                        _ => {}
                    }
                }
                _ => {}
            }
        }
        let power = (clears.cells.len() - matched) as u32;
        (clears, power)
    }
}

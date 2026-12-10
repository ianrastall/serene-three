pub const CAPACITY: usize = 144;
pub const ROW: u8 = 1;
pub const COLUMN: u8 = 2;
pub const BURST: u8 = 3;
pub const PRISM: u8 = 4;
pub const DOT: u8 = 5;

#[derive(Clone, Copy, Default, Debug, PartialEq, Eq)]
#[repr(C)]
pub struct Tile {
    pub color: u8,
    pub kind: u8,
    pub locked: u8,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Origin {
    pub row: i8,
    pub column: i8,
}

#[derive(Clone, Copy)]
pub struct Board {
    pub width: usize,
    pub cells: [Tile; CAPACITY],
}

pub struct Run {
    pub cells: Vec<usize>,
    pub horizontal: bool,
}

pub struct Group {
    pub cells: Vec<usize>,
    pub longest: usize,
    pub cross: bool,
    pub tee: bool,
}

impl Group {
    pub fn special(&self, runs: &[Run]) -> u8 {
        let run = &runs[self.longest];
        if run.cells.len() >= 5 {
            PRISM
        } else if self.cross {
            if self.tee { DOT } else { BURST }
        } else if run.horizontal {
            ROW
        } else {
            COLUMN
        }
    }

    pub fn points(&self, runs: &[Run]) -> u32 {
        let extra = self.cells.len() as u32 - 3;
        let points = 30 + 50 * extra + 10 * extra * extra.saturating_sub(1);
        let length = runs[self.longest].cells.len() as u32;
        if length >= 6 {
            points.max(400 + 200 * (length - 6))
        } else {
            points
        }
    }
}

impl Board {
    pub fn empty(width: usize) -> Self {
        Self {
            width,
            cells: [Tile::default(); CAPACITY],
        }
    }

    pub fn count(&self) -> usize {
        self.width * self.width
    }

    pub fn position(&self, index: usize) -> (i32, i32) {
        ((index / self.width) as i32, (index % self.width) as i32)
    }

    pub fn index(&self, row: i32, column: i32) -> Option<usize> {
        let width = self.width as i32;
        if (0..width).contains(&row) && (0..width).contains(&column) {
            Some(row as usize * self.width + column as usize)
        } else {
            None
        }
    }

    pub fn adjacent(&self, a: usize, b: usize) -> bool {
        if a >= self.count() || b >= self.count() {
            return false;
        }
        let ((ar, ac), (br, bc)) = (self.position(a), self.position(b));
        (ar - br).abs() + (ac - bc).abs() == 1
    }

    pub fn line_at(&self, index: usize, color: u8) -> bool {
        let (row, col) = self.position(index);
        [(0, 1), (1, 0)].into_iter().any(|(dr, dc)| {
            let mut length = 1;
            for direction in [-1, 1] {
                for distance in 1..=2 {
                    let offset = direction * distance;
                    let Some(next) = self.index(row + dr * offset, col + dc * offset) else {
                        break;
                    };
                    if self.cells[next].color != color {
                        break;
                    }
                    length += 1;
                }
            }
            length >= 3
        })
    }

    pub fn runs(&self) -> Vec<Run> {
        let mut runs = Vec::new();
        for horizontal in [true, false] {
            for line in 0..self.width {
                let index = |offset| {
                    if horizontal {
                        line * self.width + offset
                    } else {
                        offset * self.width + line
                    }
                };
                let mut start = 0;
                while start < self.width {
                    let color = self.cells[index(start)].color;
                    let mut end = start + 1;
                    while end < self.width && self.cells[index(end)].color == color {
                        end += 1;
                    }
                    if color != 0 && end - start >= 3 {
                        runs.push(Run {
                            cells: (start..end).map(index).collect(),
                            horizontal,
                        });
                    }
                    start = end;
                }
            }
        }
        runs
    }

    pub fn fill(&mut self, index: usize, skipped: u8, random: &mut Random) {
        let mut available = (1..=6).filter(|&color| color != skipped);
        let mut options = [0; 6];
        let mut count = 0;
        for color in available.clone() {
            if !self.line_at(index, color) {
                options[count] = color;
                count += 1;
            }
        }
        let color = if count > 0 {
            options[random.below(count)]
        } else {
            available
                .nth(random.below(if skipped == 0 { 6 } else { 5 }))
                .unwrap_or(1)
        };
        self.cells[index] = Tile {
            color,
            ..Tile::default()
        };
    }

    pub fn combo(&self, a: usize, b: usize) -> bool {
        let (a, b) = (self.cells[a].kind, self.cells[b].kind);
        a == PRISM || b == PRISM || (a != 0 && b != 0)
    }

    pub fn valid_move(&mut self, a: usize, b: usize) -> bool {
        if !self.adjacent(a, b) || self.cells[a].locked != 0 || self.cells[b].locked != 0 {
            return false;
        }
        if self.combo(a, b) {
            return true;
        }
        if self.cells[a].color == self.cells[b].color {
            return false;
        }
        self.cells.swap(a, b);
        let matched = self.line_at(a, self.cells[a].color) || self.line_at(b, self.cells[b].color);
        self.cells.swap(a, b);
        matched
    }

    pub fn moves(&mut self, first_only: bool) -> Vec<(usize, usize)> {
        let mut pairs = Vec::new();
        for index in 0..self.count() {
            for neighbor in [index + 1, index + self.width] {
                if self.valid_move(index, neighbor) {
                    pairs.push((index, neighbor));
                    if first_only {
                        return pairs;
                    }
                }
            }
        }
        pairs
    }

    pub fn shuffle(&mut self, skipped: u8, random: &mut Random) {
        let previous = self.cells;
        for pass in 0..64 {
            self.cells.fill(Tile::default());
            for (index, old) in previous[..self.count()].iter().enumerate() {
                self.fill(index, skipped, random);
                self.cells[index].kind = old.kind;
                if pass < 48 {
                    self.cells[index].locked = old.locked;
                }
            }
            if !self.moves(true).is_empty() {
                return;
            }
        }
        // Construct a legal swap before filling the remainder of the board.
        self.cells.fill(Tile::default());
        let [first, second] = if skipped == 1 {
            [2, 3]
        } else if skipped == 2 {
            [1, 3]
        } else {
            [1, 2]
        };
        for (index, color) in [(0, first), (1, first), (2, second), (self.width + 2, first)] {
            self.cells[index].color = color;
        }
        for (index, old) in previous[..self.count()].iter().enumerate() {
            if self.cells[index].color == 0 {
                self.fill(index, skipped, random);
            }
            self.cells[index].kind = old.kind;
        }
    }

    pub fn origin(&self, index: usize) -> Origin {
        let (row, column) = self.position(index);
        Origin {
            row: row as i8,
            column: column as i8,
        }
    }

    pub fn fall(&mut self, sideways: bool, skipped: u8, random: &mut Random) -> [Origin; CAPACITY] {
        let width = self.width;
        let mut origins = std::array::from_fn(|index| self.origin(index));
        for line in 0..width {
            let index = |offset| {
                if sideways {
                    line * width + offset
                } else {
                    (width - 1 - offset) * width + line
                }
            };
            let mut write = 0;
            for offset in 0..self.width {
                let from = index(offset);
                if self.cells[from].color != 0 {
                    let to = index(write);
                    if from != to {
                        origins[to] = self.origin(from);
                        self.cells[to] = self.cells[from];
                        self.cells[from] = Tile::default();
                    }
                    write += 1;
                }
            }
            let spawn_count = (width - write) as i8;
            for offset in write..width {
                let destination = index(offset);
                let origin = &mut origins[destination];
                if sideways {
                    origin.column += spawn_count;
                } else {
                    origin.row -= spawn_count;
                }
                self.fill(destination, skipped, random);
            }
        }
        origins
    }
}

pub fn groups(runs: &[Run]) -> Vec<Group> {
    let mut owners: [Option<(usize, bool)>; CAPACITY] = [None; CAPACITY];
    let mut parent: Vec<_> = (0..runs.len()).collect();
    let mut tees = vec![false; runs.len()];
    fn root(parent: &[usize], mut index: usize) -> usize {
        while parent[index] != index {
            index = parent[index];
        }
        index
    }
    for (i, run) in runs.iter().enumerate() {
        for (offset, &cell) in run.cells.iter().enumerate() {
            if let Some((prior, prior_end)) = owners[cell] {
                let a = root(&parent, i);
                parent[a] = root(&parent, prior);
                tees[i] |= !prior_end || (offset != 0 && offset + 1 != run.cells.len());
            } else {
                owners[cell] = Some((i, offset == 0 || offset + 1 == run.cells.len()));
            }
        }
    }
    let mut by_root: Vec<Option<Group>> = (0..runs.len()).map(|_| None).collect();
    for (i, run) in runs.iter().enumerate() {
        let group = by_root[root(&parent, i)].get_or_insert_with(|| Group {
            cells: Vec::new(),
            longest: i,
            cross: false,
            tee: false,
        });
        group.cross |= runs[group.longest].horizontal != run.horizontal;
        group.tee |= tees[i];
        if run.cells.len() > runs[group.longest].cells.len() {
            group.longest = i;
        }
        for &cell in &run.cells {
            if !group.cells.contains(&cell) {
                group.cells.push(cell);
            }
        }
    }
    by_root.into_iter().flatten().collect()
}

pub struct Random(pub u64);

impl Random {
    pub fn below(&mut self, limit: usize) -> usize {
        self.0 ^= self.0 >> 12;
        self.0 ^= self.0 << 25;
        self.0 ^= self.0 >> 27;
        (self.0.wrapping_mul(0x2545_f491_4f6c_dd1d) % limit as u64) as usize
    }

    pub fn pick_except(&mut self, limit: usize, excluded: u8) -> u8 {
        if excluded == 0 {
            return 1 + self.below(limit) as u8;
        }
        let offset = 1 + self.below(limit - 1) as u8;
        if offset >= excluded {
            offset + 1
        } else {
            offset
        }
    }
}

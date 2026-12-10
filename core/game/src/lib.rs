mod board;
mod game;
mod powers;

use game::{Frame, Game};
use std::panic::{AssertUnwindSafe, catch_unwind};
use std::slice;

const ARGUMENT: i32 = 1;
const INTERNAL: i32 = 3;

fn ffi(body: impl FnOnce() -> Option<()>) -> i32 {
    match catch_unwind(AssertUnwindSafe(body)) {
        Ok(Some(())) => 0,
        Ok(None) => ARGUMENT,
        Err(_) => INTERNAL,
    }
}

#[unsafe(no_mangle)]
extern "C" fn st_game_create(width: u32, seed: u64, out: *mut *mut Game) -> i32 {
    ffi(|| {
        let out = unsafe { out.as_mut()? };
        if !matches!(width, 8 | 12) {
            return None;
        }
        *out = Box::into_raw(Box::new(Game::new(width as usize, seed, 0)));
        Some(())
    })
}

#[unsafe(no_mangle)]
extern "C" fn st_game_destroy(game: *mut Game) -> i32 {
    ffi(|| {
        if game.is_null() {
            return None;
        }
        drop(unsafe { Box::from_raw(game) });
        Some(())
    })
}

#[unsafe(no_mangle)]
extern "C" fn st_game_reset(game: *mut Game, width: u32, seed: u64) -> i32 {
    ffi(|| {
        let game = unsafe { game.as_mut()? };
        if !matches!(width, 8 | 12) {
            return None;
        }
        *game = Game::new(width as usize, seed, game.state.best);
        Some(())
    })
}

#[unsafe(no_mangle)]
extern "C" fn st_game_snapshot(game: *const Game, out: *mut Frame) -> i32 {
    ffi(|| {
        let (game, out) = unsafe { (game.as_ref()?, out.as_mut()?) };
        *out = game.snapshot();
        Some(())
    })
}

#[unsafe(no_mangle)]
extern "C" fn st_game_turn(
    game: *mut Game,
    a: u32,
    b: u32,
    target: u32,
    outcome: *mut u32,
    frames: *mut u32,
) -> i32 {
    ffi(|| {
        let (game, outcome, frames) =
            unsafe { (game.as_mut()?, outcome.as_mut()?, frames.as_mut()?) };
        if !(5..=60).contains(&target) || !game.board.adjacent(a as usize, b as usize) {
            return None;
        }
        *outcome = game.play(a as usize, b as usize, target);
        *frames = game.frames.len() as u32;
        Some(())
    })
}

#[unsafe(no_mangle)]
extern "C" fn st_game_frame(game: *const Game, index: u32, out: *mut Frame) -> i32 {
    ffi(|| {
        let (game, out) = unsafe { (game.as_ref()?, out.as_mut()?) };
        *out = *game.frames.get(index as usize)?;
        Some(())
    })
}

#[unsafe(no_mangle)]
extern "C" fn st_game_hint(game: *mut Game, first: *mut u32, second: *mut u32) -> i32 {
    ffi(|| {
        let (game, first, second) = unsafe { (game.as_mut()?, first.as_mut()?, second.as_mut()?) };
        let (a, b) = game.hint()?;
        *first = a as u32;
        *second = b as u32;
        Some(())
    })
}

#[unsafe(no_mangle)]
extern "C" fn st_game_drain(game: *mut Game) -> i32 {
    ffi(|| {
        let game = unsafe { game.as_mut()? };
        game.state.score = game.state.score.saturating_sub(1);
        Some(())
    })
}

#[unsafe(no_mangle)]
extern "C" fn st_game_save(
    game: *const Game,
    buffer: *mut u8,
    capacity: usize,
    size: *mut usize,
) -> i32 {
    match catch_unwind(AssertUnwindSafe(|| {
        let (Some(game), Some(size)) = (unsafe { (game.as_ref(), size.as_mut()) }) else {
            return ARGUMENT;
        };
        let bytes = game.save();
        *size = bytes.len();
        if buffer.is_null() {
            return if capacity == 0 { 0 } else { ARGUMENT };
        }
        if capacity < bytes.len() {
            return 2;
        }
        unsafe { std::ptr::copy_nonoverlapping(bytes.as_ptr(), buffer, bytes.len()) };
        0
    })) {
        Ok(status) => status,
        Err(_) => INTERNAL,
    }
}

#[unsafe(no_mangle)]
extern "C" fn st_game_load(game: *mut Game, buffer: *const u8, size: usize) -> i32 {
    ffi(|| {
        let game = unsafe { game.as_mut()? };
        if buffer.is_null() || size > 1024 {
            return None;
        }
        *game = Game::load(unsafe { slice::from_raw_parts(buffer, size) })?;
        Some(())
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::board::{BURST, Board, DOT, PRISM, ROW, Run, Tile, groups};
    use crate::powers::Clears;

    #[test]
    fn games_keep_a_stable_board_with_a_valid_move() {
        for width in [8, 12] {
            for seed in 1..=10 {
                let mut game = Game::new(width, seed, 0);
                for step in 1..=70 {
                    assert!(game.board.runs().is_empty());
                    let (a, b) = game.hint().unwrap();
                    assert_eq!(game.play(a, b, 20), 1);
                    assert_eq!(game.state.moves, step);
                    assert!(game.state.best >= game.state.score);
                    let bytes = game.save();
                    assert_eq!(Game::load(&bytes).unwrap().save(), bytes);
                }
            }
        }
    }

    #[test]
    fn crossing_runs_make_one_match_and_distinguish_corner_from_tee() {
        let horizontal = || Run {
            cells: vec![0, 1, 2],
            horizontal: true,
        };
        for (vertical, expected) in [(vec![0, 8, 16], BURST), (vec![1, 9, 17], DOT)] {
            let runs = [
                horizontal(),
                Run {
                    cells: vertical,
                    horizontal: false,
                },
            ];
            let groups = groups(&runs);
            assert_eq!(groups.len(), 1);
            assert_eq!(groups[0].points(&runs), 150);
            assert_eq!(groups[0].special(&runs), expected);
        }
    }

    #[test]
    fn prism_combo_fires_other_specials() {
        let mut board = Board::empty(8);
        board.cells[..64].fill(Tile {
            color: 1,
            kind: 0,
            locked: 0,
        });
        board.cells[0] = Tile {
            color: 2,
            kind: PRISM,
            locked: 0,
        };
        board.cells[1] = Tile {
            color: 4,
            kind: 0,
            locked: 0,
        };
        board.cells[10] = Tile {
            color: 4,
            kind: ROW,
            locked: 0,
        };
        let (clear, power) = Clears::resolve(&board, &[], Some((0, 1)), &mut board::Random(42));
        assert_eq!(power, 10);
        assert_eq!(&clear.mask[8..16], &[1; 8]);
    }

    #[test]
    fn reshuffling_keeps_specials_and_anchors_when_they_leave_a_move() {
        let mut game = Game::new(8, 29, 0);
        game.board.cells[7].kind = ROW;
        game.board.cells[20].kind = PRISM;
        game.board.cells[63].locked = 1;

        game.board.shuffle(6, &mut board::Random(42));

        assert_eq!(game.board.cells[7].kind, ROW);
        assert_eq!(game.board.cells[20].kind, PRISM);
        assert_eq!(game.board.cells[63].locked, 1);
        assert!(
            game.board.cells[..64]
                .iter()
                .all(|tile| (1..6).contains(&tile.color))
        );
        assert!(game.board.runs().is_empty());
        assert!(game.hint().is_some());
        assert!(Game::load(&game.save()).is_some());
    }

    #[test]
    fn short_or_invalid_saved_runs_are_rejected() {
        let game = Game::new(12, 19, 0);
        let mut bytes = game.save();
        assert!(Game::load(&bytes[..14]).is_none());
        bytes[64] = 0;
        assert!(Game::load(&bytes).is_none());
    }
}

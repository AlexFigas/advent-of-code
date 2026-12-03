use crate::utils::*;
use std::collections::HashMap;

pub fn run() {
    let input = read_input(10);
    println!("Part 1: {}", part1(&input));
    println!("Part 2: {}", part2(&input));
}

fn parse_line(line: &str) -> (Vec<bool>, Vec<Vec<usize>>, Vec<usize>) {
    // Parse [indicator] (button) ... (button) {joltage}
    let line = line.trim();
    let indicator_end = line.find(']').expect("missing ]");
    let indicator_str = &line[1..indicator_end];
    let indicator: Vec<bool> = indicator_str.chars().map(|c| c == '#').collect();

    let joltage_start = line.find('{').expect("missing {");
    let joltage_end = line.rfind('}').expect("missing }");
    let joltage_str = &line[joltage_start + 1..joltage_end];

    let buttons_str = &line[indicator_end + 2..joltage_start - 1];

    let mut buttons: Vec<Vec<usize>> = Vec::new();
    let mut i = 0usize;
    let bs = buttons_str.as_bytes();
    while i < bs.len() {
        if bs[i] == b'(' {
            let mut j = i + 1;
            while j < bs.len() && bs[j] != b')' {
                j += 1;
            }
            let slice = &buttons_str[i + 1..j];
            let mut indices: Vec<usize> = Vec::new();
            for part in slice.split(',') {
                let s = part.trim();
                if !s.is_empty() {
                    if let Ok(v) = s.parse::<usize>() {
                        indices.push(v);
                    }
                }
            }
            if !indices.is_empty() {
                buttons.push(indices);
            }
            i = j + 1;
        } else {
            i += 1;
        }
    }

    let joltage: Vec<usize> = joltage_str
        .split(',')
        .map(|s| s.trim())
        .filter(|s| !s.is_empty())
        .map(|s| s.parse::<usize>().unwrap())
        .collect();

    (indicator, buttons, joltage)
}

// ---------- Part 1: GF(2) Gaussian Elimination ----------
fn solve_part1(indicator: &[bool], buttons: &[Vec<usize>]) -> u64 {
    let n_lights = indicator.len();
    let n_buttons = buttons.len();
    let inf = u64::from(u32::MAX);

    if n_buttons == 0 {
        return if indicator.iter().all(|&x| !x) { 0 } else { inf };
    }

    // matrix: n_lights x (n_buttons + 1)
    let mut matrix: Vec<Vec<u8>> = vec![vec![0u8; n_buttons + 1]; n_lights];

    for (b_idx, btn) in buttons.iter().enumerate() {
        for &light_idx in btn {
            if light_idx < n_lights {
                matrix[light_idx][b_idx] ^= 1;
            }
        }
    }

    for (i, &v) in indicator.iter().enumerate() {
        matrix[i][n_buttons] = if v { 1 } else { 0 };
    }

    let mut pivot_row = 0usize;
    let mut pivot_cols: Vec<usize> = Vec::new();

    for col in 0..n_buttons {
        let mut found = false;
        for row in pivot_row..n_lights {
            if matrix[row][col] == 1 {
                matrix.swap(pivot_row, row);
                found = true;
                break;
            }
        }
        if !found {
            continue;
        }
        pivot_cols.push(col);
        for row in 0..n_lights {
            if row != pivot_row && matrix[row][col] == 1 {
                for c in 0..(n_buttons + 1) {
                    matrix[row][c] ^= matrix[pivot_row][c];
                }
            }
        }
        pivot_row += 1;
    }

    for row in pivot_row..n_lights {
        if matrix[row][n_buttons] == 1 {
            return inf;
        }
    }

    let mut is_pivot = vec![false; n_buttons];
    for &col in &pivot_cols {
        is_pivot[col] = true;
    }

    let free_vars: Vec<usize> = (0..n_buttons).filter(|&i| !is_pivot[i]).collect();
    let mut min_presses = inf;
    let num_free = free_vars.len();

    let limit: usize = if num_free > 20 { 1000 } else { 1usize << num_free };

    for combo in 0..limit {
        let mut solution = vec![0u8; n_buttons];
        for (idx, &free_col) in free_vars.iter().enumerate() {
            if (combo >> idx) & 1 == 1 {
                solution[free_col] = 1;
            }
        }
        for (r, &pivot_col) in pivot_cols.iter().enumerate() {
            let mut val = matrix[r][n_buttons];
            for j in 0..n_buttons {
                if j != pivot_col {
                    val ^= matrix[r][j] & solution[j];
                }
            }
            solution[pivot_col] = val;
        }
        let presses: usize = solution.iter().map(|&x| x as usize).sum();
        if (presses as u64) < min_presses {
            min_presses = presses as u64;
        }
    }

    if min_presses == inf { inf } else { min_presses }
}

// ---------- Part 2: Halving by parity ----------
// Split any solution as x = p + 2y, where p holds the buttons pressed an odd number of times.
// Pressing p once must give every counter its target's parity (the part 1 problem), and y must
// then solve the halved target (target - A·p) / 2, so
//   presses(target) = min over such p of |p| + 2 * presses((target - A·p) / 2)
fn solve_part2(buttons: &[Vec<usize>], joltage: &[usize]) -> u64 {
    let n_counters = joltage.len();
    let inf = u64::from(u32::MAX);

    // Counter increments from pressing each subset of buttons once.
    let n_subsets = 1usize << buttons.len();
    let mut increments: Vec<Vec<usize>> = vec![vec![0; n_counters]; n_subsets];
    for mask in 1..n_subsets {
        let mut inc = increments[mask & (mask - 1)].clone();
        for &counter in &buttons[mask.trailing_zeros() as usize] {
            if counter < n_counters {
                inc[counter] += 1;
            }
        }
        increments[mask] = inc;
    }

    // Fewest presses for each distinct increment, grouped by the increment's parity.
    let mut cheapest: HashMap<Vec<usize>, u64> = HashMap::new();
    for (mask, inc) in increments.into_iter().enumerate() {
        let presses = u64::from(mask.count_ones());
        let best = cheapest.entry(inc).or_insert(presses);
        *best = (*best).min(presses);
    }
    let mut by_parity: HashMap<Vec<bool>, Vec<(Vec<usize>, u64)>> = HashMap::new();
    for (inc, presses) in cheapest {
        let parity = inc.iter().map(|&v| v % 2 == 1).collect();
        by_parity.entry(parity).or_default().push((inc, presses));
    }

    let mut memo: HashMap<Vec<usize>, Option<u64>> = HashMap::new();
    fewest_presses(joltage, &by_parity, &mut memo).unwrap_or(inf)
}

fn fewest_presses(
    target: &[usize],
    by_parity: &HashMap<Vec<bool>, Vec<(Vec<usize>, u64)>>,
    memo: &mut HashMap<Vec<usize>, Option<u64>>,
) -> Option<u64> {
    if target.iter().all(|&t| t == 0) {
        return Some(0);
    }
    if let Some(&known) = memo.get(target) {
        return known;
    }

    let parity: Vec<bool> = target.iter().map(|&t| t % 2 == 1).collect();
    let mut best: Option<u64> = None;
    for (inc, presses) in by_parity.get(&parity).into_iter().flatten() {
        if inc.iter().zip(target).any(|(&i, &t)| i > t) {
            continue;
        }
        let half: Vec<usize> = target.iter().zip(inc).map(|(&t, &i)| (t - i) / 2).collect();
        if let Some(rest) = fewest_presses(&half, by_parity, memo) {
            let total = presses + 2 * rest;
            best = Some(best.map_or(total, |b| b.min(total)));
        }
    }

    memo.insert(target.to_vec(), best);
    best
}

fn part1(input: &str) -> u128 {
    let mut vals: u128 = 0;
    for line in input.lines() {
        if line.trim().is_empty() { continue; }
        let (indicator, buttons, _j) = parse_line(line);
        let r = solve_part1(&indicator, &buttons);
        let add = if r == u64::from(u32::MAX) { 0 } else { r as u128 };
        vals += add;
    }
    vals
}

fn part2(input: &str) -> u128 {
    let mut vals: u128 = 0;
    for line in input.lines() {
        if line.trim().is_empty() { continue; }
        let (_ind, buttons, joltage) = parse_line(line);
        let r = solve_part2(&buttons, &joltage);
        let add = if r == u64::from(u32::MAX) { 0 } else { r as u128 };
        vals += add;
    }
    vals
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_part1() {
        let example = read_test_input(10);
        assert_eq!(part1(&example), 7u128);
    }

    #[test]
    fn test_part2() {
        let example = read_test_input(10);
        assert_eq!(part2(&example), 33u128);
    }
}

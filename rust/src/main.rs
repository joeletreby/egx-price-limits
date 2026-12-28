//! What a daily price limit does to someone who must sell in a crash.
//!
//! One stock falls sharply after bad news. Part of the fall is real and part is panic that fades.
//! Prices may not leave a band around the previous close. When the price buyers would pay is
//! below the band, there are no buyers and the seller waits.
mod rng;
use rng::Rng;

struct Rules {
    name: &'static str,
    limit: Option<f64>,
    halt: bool,
}

const MINUTES: i32 = 240; // length of a session (assumed)
const HALT: i32 = 10;
const HALT_AT: f64 = 0.10;
const DAILY_VOL: f64 = 0.03;

struct Outcome {
    days: f64,
    price: f64,
    no_limit_price: f64,
}

/// The seller decides at a random moment on day one, just after the news, and sells at the first chance.
fn crash(g: &mut Rng, rules: &Rules, drop: f64, panic_share: f64, half_life_days: f64) -> Outcome {
    let minutes = MINUTES as f64;
    let (real, panic, step) = (drop * (1.0 - panic_share), drop * panic_share, DAILY_VOL / minutes.sqrt());
    let fade = 0.5f64.powf(1.0 / (half_life_days * minutes));
    let news = g.below(MINUTES as u64 / 2) as i32;
    let decide = news + 1 + g.below(15) as i32;
    let (mut walk, mut fear, mut close, mut unlimited) = (0.0, 0.0, 1.0, 0.0);
    for day in 0..60 {
        let (mut last, mut halted, mut halt_left) = (close, false, 0);
        for m in 0..MINUTES {
            walk += step * g.normal();
            let after = day > 0 || m >= news;
            if day == 0 && m == news { fear = panic } else { fear *= fade }
            let wanted = f64::exp(walk) * (1.0 - if after { real } else { 0.0 } - fear); // what buyers would pay
            let selling = day > 0 || m >= decide;
            if selling && unlimited == 0.0 {
                unlimited = wanted;
            }
            if halt_left > 0 {
                halt_left -= 1;
                continue;
            }
            let low = rules.limit.map_or(0.0, |l| close * (1.0 - l));
            last = wanted.max(low);
            if rules.halt && !halted && last < close * (1.0 - HALT_AT) {
                halted = true;
                halt_left = HALT;
                continue;
            }
            if selling && wanted >= low {
                return Outcome { days: day as f64 + m as f64 / minutes - decide as f64 / minutes, price: wanted, no_limit_price: unlimited };
            }
        }
        close = last;
    }
    Outcome { days: 60.0, price: close, no_limit_price: unlimited }
}

#[derive(Default)]
struct Summary {
    days: f64,
    price: f64,
    worst_wait: f64,
    stuck: f64,
    regret: f64,
}

fn study(rules: &Rules, drop: f64, panic_share: f64, n: usize, seed: u64) -> Summary {
    let mut r = Summary::default();
    let (mut waits, k) = (Vec::with_capacity(n), n as f64);
    for i in 0..n {
        // The same crashes for every set of rules.
        let o = crash(&mut Rng::new(seed + i as u64), rules, drop, panic_share, 1.0);
        r.days += o.days / k;
        r.price += o.price / k;
        r.stuck += (o.days > 0.5) as u8 as f64 / k;
        r.regret += (o.price < o.no_limit_price) as u8 as f64 / k;
        waits.push(o.days);
    }
    waits.sort_by(f64::total_cmp);
    r.worst_wait = waits[n * 95 / 100];
    r
}

const RULES: [Rules; 4] = [
    Rules { name: "none", limit: None, halt: false },
    Rules { name: "20% + halt", limit: Some(0.20), halt: true },
    Rules { name: "10%", limit: Some(0.10), halt: false },
    Rules { name: "5%", limit: Some(0.05), halt: false },
];

fn drops(n: usize) {
    println!("rules,drop,panic,days,worst_wait,stuck,price,worse_off");
    for r in &RULES {
        for panic in [0.0, 0.5] {
            for d in (5..=50).step_by(5) {
                let drop = d as f64 / 100.0;
                let x = study(r, drop, panic, n, 1);
                println!("{},{drop:.2},{panic:.1},{:.6},{:.6},{:.6},{:.6},{:.6}", r.name, x.days, x.worst_wait, x.stuck, x.price, x.regret);
            }
        }
    }
}

fn panics(n: usize) {
    println!("rules,panic,days,price");
    for r in &RULES {
        for k in 0..=10 {
            let panic = k as f64 / 10.0;
            let x = study(r, 0.35, panic, n, 1);
            println!("{},{panic:.1},{:.6},{:.6}", r.name, x.days, x.price);
        }
    }
}

fn main() {
    let n = match std::env::args().nth(1).as_deref() {
        Some("check") => 200,
        Some("run") => 20_000,
        _ => return eprintln!("usage: check | run"),
    };
    drops(n);
    panics(n);
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn without_limits_the_seller_gets_out_at_once() {
        let x = study(&RULES[0], 0.35, 0.0, 3000, 3);
        assert!(x.days == 0.0 && (x.price - 0.65).abs() < 0.01);
    }

    #[test]
    fn waiting_helps_only_when_the_fall_is_panic() {
        let gain = |panic| study(&RULES[1], 0.35, panic, 3000, 3).price - study(&RULES[0], 0.35, panic, 3000, 3).price;
        assert!(gain(0.0).abs() < 0.02 && gain(1.0) > 0.05);
    }
}

// What a daily price limit does to someone who must sell in a crash.
//
// One stock falls sharply after bad news. Part of the fall is real and part is panic that fades.
// Prices may not leave a band around the previous close. When the price buyers would pay is
// below the band, there are no buyers and the seller waits.
#include "rng.hpp"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

struct Rules { const char* name; double limit; bool halt; }; // limit 0 means none
struct Result { double days = 0, price = 0, worst_wait = 0, stuck = 0, regret = 0; };

constexpr int MINUTES = 240, HALT = 10;        // length of a session (assumed) and of a halt
constexpr double HALT_AT = 0.10, DAILY_VOL = 0.03;

struct Outcome { double days, price, no_limit_price; };

// The seller decides at a random moment on day one, just after the news, and sells at the first chance.
static Outcome crash(Rng& g, const Rules& rules, double drop, double panic_share, double half_life_days) {
    const double real = drop * (1 - panic_share), panic = drop * panic_share, step = DAILY_VOL / std::sqrt(double(MINUTES));
    const double fade = std::pow(0.5, 1.0 / (half_life_days * MINUTES));
    const int news = int(g.below(MINUTES / 2)), decide = news + 1 + int(g.below(15));
    double walk = 0, fear = 0, close = 1.0, unlimited = 0;
    bool halted_down = false;
    int halt_left = 0;
    for (int day = 0; day < 60; ++day) {
        double last = close;
        for (int m = 0; m < MINUTES; ++m) {
            walk += step * g.normal();
            const bool after = day > 0 || m >= news;
            if (day == 0 && m == news) fear = panic; else fear *= fade;
            const double wanted = std::exp(walk) * (1 - (after ? real : 0.0) - fear); // what buyers would pay
            const bool selling = day > 0 || m >= decide;
            if (selling && unlimited == 0) unlimited = wanted;
            if (halt_left > 0) { --halt_left; continue; }
            const double low = rules.limit > 0 ? close * (1 - rules.limit) : 0.0;
            const bool buyers = wanted >= low;
            last = std::max(wanted, low);
            if (rules.halt && !halted_down && last < close * (1 - HALT_AT)) { halted_down = true; halt_left = HALT; continue; }
            if (selling && buyers) return {day + double(m) / MINUTES - double(decide) / MINUTES, wanted, unlimited};
        }
        close = last;
        halted_down = false;
        halt_left = 0;
    }
    return {60, close, unlimited};
}

static Result study(const Rules& rules, double drop, double panic_share, int n, std::uint64_t seed) {
    Result r;
    std::vector<double> waits;
    for (int i = 0; i < n; ++i) {
        Rng g(seed + std::uint64_t(i)); // the same crashes for every set of rules
        const Outcome o = crash(g, rules, drop, panic_share, 1.0);
        r.days += o.days / n; r.price += o.price / n;
        r.stuck += (o.days > 0.5) / double(n);
        r.regret += (o.price < o.no_limit_price) / double(n);
        waits.push_back(o.days);
    }
    std::sort(waits.begin(), waits.end());
    r.worst_wait = waits[std::size_t(n) * 95 / 100];
    return r;
}

static const Rules RULES[] = {{"none", 0, false}, {"20% + halt", 0.20, true}, {"10%", 0.10, false}, {"5%", 0.05, false}};

static void drops(std::FILE* f, int n) {
    std::fprintf(f, "rules,drop,panic,days,worst_wait,stuck,price,worse_off\n");
    for (const Rules& r : RULES)
        for (double panic : {0.0, 0.5})
            for (int d = 5; d <= 50; d += 5) {
                const Result x = study(r, d / 100.0, panic, n, 1);
                std::fprintf(f, "%s,%.2f,%.1f,%.6f,%.6f,%.6f,%.6f,%.6f\n", r.name, d / 100.0, panic, x.days, x.worst_wait, x.stuck, x.price, x.regret);
            }
}
static void panics(std::FILE* f, int n) {
    std::fprintf(f, "rules,panic,days,price\n");
    for (const Rules& r : RULES)
        for (int k = 0; k <= 10; ++k) {
            const Result x = study(r, 0.35, k / 10.0, n, 1);
            std::fprintf(f, "%s,%.1f,%.6f,%.6f\n", r.name, k / 10.0, x.days, x.price);
        }
}

static int test() {
    int bad = 0;
    auto check = [&](bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok " : "BAD", what); bad += !ok; };
    const Result none = study(RULES[0], 0.35, 0, 4000, 3), egx = study(RULES[1], 0.35, 0, 4000, 3), five = study(RULES[3], 0.35, 0, 4000, 3);
    check(none.days == 0 && std::abs(none.price - 0.65) < 0.01, "with no limits the seller gets out at once, at the full fall");
    check(egx.stuck > 0.99, "a 35% real fall traps the seller past the first day under a 20% limit");
    // Falling 35% in steps of 5% needs n closes with 0.95^n <= 0.65, which is 9 days.
    check(five.days > 6.5 && five.days < 9.5, "a 5% limit takes about eight sessions to fall 35%");
    check(std::abs(five.price - none.price) < 0.02, "when the fall is real, waiting does not improve the price");
    const Result panic = study(RULES[1], 0.35, 1, 4000, 3), panic_none = study(RULES[0], 0.35, 1, 4000, 3);
    check(panic.price > panic_none.price + 0.05, "when the fall is panic, being made to wait pays");
    return bad;
}

int main(int argc, char** argv) {
    const std::string cmd = argc > 1 ? argv[1] : "";
    if (cmd == "test") return test();
    if (cmd == "check") return drops(stdout, 200), panics(stdout, 200), 0;
    if (cmd == "run" && argc > 2) {
        for (const char* name : {"/drops.csv", "/panic.csv"}) {
            std::FILE* f = std::fopen((std::string(argv[2]) + name).c_str(), "w");
            if (!f) return std::puts("cannot write results"), 1;
            (name[1] == 'd' ? drops : panics)(f, 20000);
            std::fclose(f);
        }
        return 0;
    }
    return std::puts("usage: test | check | run DIR"), 1;
}

# egx-price-limits

When a stock crashes on the Egyptian Exchange, it can fall at most 20% in a day. This simulation asks whether that helps someone who needs to sell.

![Waiting time and sale price](results/limits.png)

## Results

20,000 simulated crashes for each case. A stock falls 35% on bad news:

| Rule | Average wait | Price if the fall is real | Price if it is all panic |
| --- | --- | --- | --- |
| No limit | none | 65.0 | 65.8 |
| 20% limit with a halt (EGX) | 0.9 sessions | 65.1 | 78.3 |
| 10% limit | 3.2 sessions | 65.1 | 81.6 |
| 5% limit | 7.5 sessions | 65.3 | 88.7 |

Prices are a percentage of the previous close. Waits are for a real fall.

- **If the bad news is real, limits only delay the loss.** The seller gets the same price, later.
- **If the fall is panic, being forced to wait pays.** The EGX rule saves about 12 points.
- **Tighter is not free.** A 5% limit protects best against panic, but traps sellers for more than a week when the news is real.

## How it works

Part of the fall is real and part is panic that halves each session. The stock may not leave a band around the previous close. While the price buyers would pay is below the band, nobody buys and the seller waits. The EGX case also stops trading for 10 minutes once the price is down 10%. All rules face the same simulated crashes.

## Run it

Needs a C++20 compiler and Rust. Python is only for the charts.

```
make test
pip install -r requirements.txt
make results     # rebuilds the tables and charts
```

`cpp/` and `rust/` hold the same program. `make test` checks each one, then checks that both print exactly the same numbers.

## Limits

- This is a model, not a study of real Egyptian crashes.
- EGX measures its 10% trigger on an average price. The model uses the current price.
- The four-hour session, 3% daily volatility and one-session half-life of panic are assumptions.
- Limits do not change behaviour here. In reality, traders may rush to sell before a limit is reached.

## References

- [Trading system rules, The Egyptian Exchange](https://www.egx.com.eg/en/trading_system.aspx): 20% daily limit and a 10-minute halt at 10%, checked December 2026.
- [On circuit breakers and price limits](https://focus.world-exchanges.org/articles/circuit-breakers-price), World Federation of Exchanges, by the then chairman of EGX.

Built with Claude as a coding assistant.

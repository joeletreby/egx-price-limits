from pathlib import Path

import pandas as pd
from style import AQUA, BLUE, GREY, ORANGE, plt

R = Path(__file__).parents[1] / "results"
LOOK = {"none": (GREY, "No limit"), "20% + halt": (BLUE, "20% limit, 10-minute halt (EGX)"), "10%": (AQUA, "10% limit"), "5%": (ORANGE, "5% limit")}
d = pd.read_csv(R / "drops.csv"); p = pd.read_csv(R / "panic.csv")
fig, ax = plt.subplots(1, 2, figsize=(10, 4))
for k, (c, label) in LOOK.items():
    a = d[(d.rules == k) & (d.panic == 0)]; b = p[p.rules == k]
    ax[0].plot(a["drop"] * 100, a.days, color=c, label=label)
    ax[1].plot(b.panic * 100, b.price * 100, color=c, label=label)
ax[0].set_title("Sessions before the seller gets out"); ax[0].set_xlabel("Size of the fall (%), all of it real"); ax[0].set_ylabel("Sessions"); ax[0].legend()
ax[1].set_title("Price the seller gets after a 35% fall"); ax[1].set_xlabel("Share of the fall that is panic (%)"); ax[1].set_ylabel("% of the previous close"); ax[1].set_ylim(60, 95)
fig.tight_layout(); fig.savefig(R / "limits.png")

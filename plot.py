import csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

with open("lottery.csv") as f:
    rows = list(csv.reader(f))
header, data = rows[0], rows[1:]
x = [int(r[0]) for r in data]
for col in range(1, 4):
    plt.plot(x, [int(r[col]) for r in data], marker="o", label=header[col])
plt.xlabel("Sample (every 50 timer ticks)")
plt.ylabel("Times scheduled (cumulative)")
plt.title("xv6 lottery scheduler, 30:20:10 tickets")
plt.legend()
plt.grid(alpha=0.3)
plt.savefig("lottery_graph.png", dpi=150)
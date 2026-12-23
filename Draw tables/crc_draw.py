import matplotlib.pyplot as plt
from matplotlib.ticker import FixedLocator, FixedFormatter, NullLocator


sizes = [1, 4, 16, 64, 256, 1024, 4096, 16384, 65536, 262144, 1048576]

data = {
    "CRC-32": {"CPU": [0.160042, 0.157613, 0.159259, 0.159586, 0.160688,
       0.159913, 0.160160, 0.160268, 0.160124, 0.160249, 0.160292],
               "IAA": [0.00461199, 0.558055, 1.4516, 2.50658, 3.04407,
       3.52134, 3.57143, 3.62766, 3.58924, 3.63394, 3.59039]},
    "CRC-64": {"CPU": [0.437887, 0.443157, 0.443126, 0.435699, 0.442232,
       0.441872, 0.442093, 0.441840, 0.442034, 0.441974, 0.441933],
               "IAA": [0.168959, 0.582744, 1.51676, 2.72676, 3.34561,
       3.54046, 3.59586, 3.60821, 3.61118, 3.61199, 3.61217]},
}
colors = {"CPU": "#1f77b4", "IAA": "#ff7f0e"}

fig, axes = plt.subplots(1, 2, figsize=(6.4, 2.4), dpi=200, sharey=True)

for ax, (name, series) in zip(axes, data.items()):
    for label, values in series.items():
        ax.plot(sizes, values, marker="o", color=colors[label], label=label)
    ax.set_xscale("log")
    ax.set_xlim(10**0, 10**5)
    ax.set_xticks([10**1, 10**3, 10**5])
    ax.set_xlabel("Size (MB)")
    ax.set_title(name, fontsize=9)
    ax.yaxis.set_major_locator(FixedLocator([0.1, 1, 3.5]))
    ax.yaxis.set_major_formatter(FixedFormatter(["0.1", "1", "3.5"]))
    ax.yaxis.set_minor_locator(NullLocator())
    ax.grid(True, which="major", linestyle="--", linewidth=0.6, alpha=0.7)
    
ax.legend(loc="center right", frameon=False)
axes[0].set_ylabel("Throughput (GB/s)")
fig.tight_layout()
fig.savefig("throughput_crc32_crc64.png")






# # Install virtual environment support
# sudo apt update
# sudo apt install python3-full python3-venv -y

# # Create virtual environment
# python3 -m venv ~/myenv

# # Activate it
# source ~/myenv/bin/activate

# # Upgrade pip
# python -m pip install --upgrade pip

# # Install your package
# pip install package_name
# deactivate
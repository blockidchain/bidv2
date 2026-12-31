# BLOCKIDCOIN (BID) 3.0

BLOCKIDCOIN (BID) is a Proof of Stake cryptocurrency with masternodes and cold staking.
BID 3.0 is a **new chain** (PIVX 4.x base) with a fixed 500,000,000 BID maximum supply, a blockchain-enforced premine vesting schedule and a public transparency dashboard.

- Website: https://blockidcoin.com
- Explorer: https://bidexplorer.chainnomy.com
- Transparency (supply, allocations, vesting): https://bidexplorer.chainnomy.com/transparency/
- Guides (staking, masternodes, cold staking): https://bidexplorer.chainnomy.com/guides/
- Downloads: [Releases](https://github.com/blockidchain/bidv2/releases/latest) (Windows, Linux, Ubuntu daemon; macOS coming soon)

> BID 3.0 does not connect to the old BID 2.x network. Use the 3.0 wallet only.

## Specification

| | |
|---|---|
| Coin name & ticker | BLOCKIDCOIN (BID) |
| Consensus | PoW blocks 2–1,000 (Quark), then Proof of Stake + masternodes |
| Block time | 60 seconds |
| Maximum supply | **500,000,000 BID** (enforced by consensus) |
| Premine | 5,000,000 BID in block 1, vested (see below) |
| Minimum stake | 1,000 BID per stake input |
| Minimum stake age | 2 hours (100 confirmations) |
| Coin maturity | 90 blocks |
| Stake splitting | Off by default (`setstakesplitthreshold` to turn on) |
| Cold staking | Yes (P2CS) |
| P2P port | 8351 |
| RPC port | 8352 |
| Testnet ports | 18351 / 18352 |

## Block rewards

| Blocks | Reward |
|---|---|
| 1 | 5,000,000 BID premine (vested) |
| 2 – 1,000 | 250 BID PoW |
| 1,001 → | PoS, by phase (table below) |

A phase is 50,000 blocks (about 35 days). Each phase the block reward grows 5% and the staker reward 0.5%; the masternode gets the rest. Masternode collateral rises 5,000 BID per phase, up to 75,000 BID.

| Phase | Blocks | Block reward | Staker | Masternode | MN collateral |
|---|---|---|---|---|---|
| 0 | 1,001 – 50,000 | 10.00000000 | 0.75000000 | 9.25000000 | 10,000 |
| 1 | 50,001 – 100,000 | 10.50000000 | 0.75375000 | 9.74625000 | 15,000 |
| 2 | 100,001 – 150,000 | 11.02500000 | 0.75751875 | 10.26748125 | 20,000 |
| 3 | 150,001 – 200,000 | 11.57625000 | 0.76130634 | 10.81494366 | 25,000 |
| 4 | 200,001 – 250,000 | 12.15506250 | 0.76511288 | 11.38994962 | 30,000 |
| 5 | 250,001 – 300,000 | 12.76281563 | 0.76893844 | 11.99387719 | 35,000 |
| 6 | 300,001 – 350,000 | 13.40095641 | 0.77278313 | 12.62817328 | 40,000 |
| 7 | 350,001 – 400,000 | 14.07100423 | 0.77664705 | 13.29435718 | 45,000 |
| 8 | 400,001 – 450,000 | 14.77455444 | 0.78053028 | 13.99402416 | 50,000 |
| 9 | 450,001 – 500,000 | 15.51328216 | 0.78443293 | 14.72884923 | 55,000 |
| 10 | 500,001 – 550,000 | 16.28894627 | 0.78835510 | 15.50059117 | 60,000 |
| 11 | 550,001 – 600,000 | 17.10339358 | 0.79229687 | 16.31109671 | 65,000 |
| 12 | 600,001 – 650,000 | 17.95856326 | 0.79625836 | 17.16230490 | 70,000 |
| 13 | 650,001 – 500M cap | 18.85649142 | 0.80023965 | 18.05625177 | 75,000 |

- When no masternode is paid in a block, the masternode share is **not created** (it is never issued later), so the real supply can end below 500M.
- After a collateral change, the old collateral is accepted for 50 blocks but no longer paid; owners move to the new amount.
- Transaction fees of each PoS block: 60% masternode, 20% staker, 20% team.

## Premine and vesting

5,000,000 BID in block 1, split into 6 allocations. Each allocation unlocks **10% at launch, then 10% every year** (525,600 blocks). Locked parts can't be spent or staked; every node rejects them until their unlock block.

| Allocation | Share | Amount |
|---|---|---|
| Core team | 40% | 2,000,000 |
| Blockchain Support | 30% | 1,500,000 |
| Marketing & Publicity | 13% | 650,000 |
| Community growth | 10% | 500,000 |
| Partnerships | 5% | 250,000 |
| Advisors | 2% | 100,000 |

Live figures: `getsupplyinfo` (RPC) or the [transparency dashboard](https://bidexplorer.chainnomy.com/transparency/).

Supply API: `https://bidexplorer.chainnomy.com/api/supply/total`, `/api/supply/circulating`, `/api/supply/max`.

## Install

**Windows:** run `BID-Windows-Setup`, or unzip `BID-Windows-QT` and start `blockidcoin-qt.exe`.

**Linux desktop:** unzip `BID-Linux-QT` and run `./blockidcoin-qt` (x86_64, Ubuntu 20.04+).

**VPS / server (Ubuntu 20.04+):**
```
unzip BID-Ubuntu-Daemon.zip
sudo install -m 755 BID-Ubuntu-Daemon/blockidcoin* /usr/local/bin/
blockidcoind -daemon
blockidcoin-cli getblockchaininfo
```

Data folder: Windows `%APPDATA%\BID`, Linux `~/.blockidcoin`. Config file: `blockidcoin.conf` (Wallet.conf button on the wallet top bar).

## Masternode: one-line VPS install

On a fresh Ubuntu 20.04 / 22.04 / 24.04 VPS (64-bit, 1 GB RAM or more), as root:

```bash
wget -qO bid-mn-install.sh https://raw.githubusercontent.com/blockidchain/bidv2/main/contrib/masternode/bid-mn-install.sh
sudo bash bid-mn-install.sh
```

The script downloads the latest release (checks its SHA256), creates the `bid` user, `blockidcoin.conf` (port 8351, seed nodes),
a systemd service, a firewall rule and a masternode key. At the end it prints the line for your wallet's `masternode.conf`:

```
MN1 VPS_IP:8351 MASTERNODE_KEY COLLATERAL_TXID COLLATERAL_INDEX
```

Then in the wallet:
1. Send **exactly** the collateral (10,000 BID in phase 0, +5,000 each phase) to a new address of your own and wait 15 confirmations.
2. Run `getmasternodeoutputs` in Tools → Debug console for the txid and index, put them in `masternode.conf`, restart the wallet.
3. Start the masternode on the Masternodes page.

Options: `-k KEY` (use a key made in the wallet with `createmasternodekey`), `-i IP`, `--update` (update to the latest release),
`--node` (plain node for exchanges and pools, no masternode). The collateral is locked for 1 year after it is sent.

## Build from source

See [doc/build-unix.md](doc/build-unix.md) and the `depends/` system.
```
./autogen.sh
./configure
make
```

## License

Released under the MIT license; see [COPYING](COPYING).

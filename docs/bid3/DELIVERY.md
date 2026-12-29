# BID 3.0: delivery plan (short)

Last update: 2026-12-25. Launch: **Dec 25, 2026**.

## 1. How BID 3.0 works
- **Coin:** BID, max 500,000,000. Block every 1 minute.
- **Block 1:** premine 5,000,000 BID, split into 6 allocations. Each allocation unlocks 10% at launch, then 10% every year.
- **Blocks 2–1000:** PoW (mining), 250 BID per block.
- **Block 1001 onward:** PoS (staking) + masternodes.
  - Minimum stake: 1,000 BID per coin output.
  - Masternode collateral: 10,000 BID now, then a bigger amount each phase (every 50,000 blocks). Old collateral is kept for 50 blocks after a change.
  - No masternode on the network → the masternode share is not created (fewer coins made).
  - New masternode collateral is locked for 1 year.
- **Wallet:** Windows, Mac, Linux. Electric blue theme, live price, "Powered by Chainnomy".
- **Seed nodes:** 3 servers help new wallets find the network.

## 2. Done ✅
| Part | State |
|---|---|
| Chain rules (rewards, cap, premine, vesting, collateral, min stake) | ✅ Coded + tested |
| No-masternode rule | ✅ Coded + tested |
| New network, spork keys, testnet, seed IPs | ✅ |
| Wallet branding (logo, splash, icons, Chainnomy) | ✅ Checked on screen |
| Node build + regtest test | ✅ Pass |
| Reward math (exactly 500M) | ✅ Pass |
| 2-node masternode test (paid every PoS block) | ✅ Pass (bug from BID 2.0 fixed) |
| Supply API script (`supply-api.py`) | ✅ Written |
| Smart masternode monitor + scam warning (wallet) | ✅ Added + tested |

## 3. Missing ❌
**Our side**
1. Release builds: Windows + Linux (running), Mac.
2. Phase-change test (old collateral works 50 blocks after a change).
3. Testnet on the seed servers.
4. Explorer + supply API on a server.
5. ~~Transparency dashboard page~~ ✅ https://bidexplorer.chainnomy.com/transparency/ (+ guides at /guides/)

**From the client**
1. ~~6 allocation addresses~~ ✅ added (2026-12-25).
2. ~~Chainnomy link~~ ✅ https://chainnomy.com (added).
3. Fee split 60% MN / 20% stakers / 20% team **from launch** ✅ coded, team address `GePTNHFcHVDiPpYtfTQTrekCFsAdGJ5x3M`.
4. ~~Explorer domain~~ ✅ bidexplorer.chainnomy.com → 104.238.176.248 (SSH access already provided).
5. Optional: known scam addresses for the wallet's scam list.

## 4. What we add when the client replies
| Client sends | We put it in |
|---|---|
| 6 addresses | `src/chainparams.cpp` (mainnet vesting list) |
| Chainnomy link | `src/qt/blockidcoin/navmenuwidget.cpp` (`CHAINNOMY_URL`) |
| Fee split answer | Block reward code + test again |
Then: rebuild → test → release builds again.

## 5. Where it is hosted
| What | Where |
|---|---|
| Seed node 1 | BSEED-01 · 155.138.149.22 |
| Seed node 2 | BSEED-02 · 199.247.1.227 |
| Seed node 3 | BSEED-03 · 104.156.233.29 |
| Explorer + supply API + binaries | SBE-BINARY-SERVER · 104.238.176.248 · bidexplorer.chainnomy.com |
| Other explorers (client) | Chainnomy will host most explorers on one server; BID explorer is one of them |
| Exchange wallet | Existing Sharesbits wallet server |
| Source code | GitHub (private): mahadi0406/blockidcoin-core |
| BID website | blockidcoin.com (separate from Chainnomy) |
| Wallet downloads | GitHub Releases or blockidcoin.com |

Each server: Ubuntu, SSH keys only, firewall open for port 8351 (P2P).

## 6. Launch steps (Dec 25)
1. Put the client data in, rebuild, run all tests.
2. Make the release builds (Windows, Mac, Linux) and upload them.
3. Start `blockidcoind` on the 3 seed servers.
4. Mine block 1 (premine to the 6 allocations).
5. Mine PoW to block 1000 (miners and the team).
6. **Before block ~900:** stakers send coins to themselves as 1,000+ BID outputs, so staking can start at block 1001.
7. Start masternodes (10,000 BID collateral each).
8. Start the explorer + supply API. Put the supply links on CoinGecko / CoinMarketCap.
9. Announce: wallet download links + explorer link.

## 7. What the client gets
- Wallet downloads: Windows `.zip`, Mac `.dmg`, Linux `.zip`.
- Running network: 3 seed nodes + explorer.
- Supply API links: `/api/supply`, `/total`, `/circulating`, `/max`, `/locked`, `/allocations`, `/vesting`.
- Guides: how to stake, how to run a masternode.
- Source code on GitHub.

## 8. After launch (Phase 2, quoted separately: $4,000)
(Masternode monitor + scam warning already added in 3.0.)
1. ~~AI wallet assistant~~ ✅ added 2026-12-29 (needs the Claude API key on the explorer server)
2. ~~ID/KYC + AI ID check~~ removed for now (2026-12-29): not needed for launch; ask the client again after launch (recommended provider if needed: Didit)

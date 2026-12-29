# BID 3.0: decisions (agreed with the client)

Don't change these without the client's OK. Add new ones with a date.

| Date | Decision |
|---|---|
| 2026-12 | Fresh chain with a new genesis (not a fork of the old BID chain); new network magic and ports 8351/8352 |
| 2026-12 | Max supply **500,000,000 BID**, enforced by consensus; last block pro rata |
| 2026-12 | Premine **5,000,000 BID** in block 1, paid to a **vesting table** (address, amount, unlock height); locked coins can't be spent or staked |
| 2026-12 | PoW blocks 2–1000 at **250 BID** each |
| 2026-12 | PoS reward **10 BID** in phase 0, **+5% per phase**; staker **0.75 BID** +0.5% per phase; masternode gets the rest. 50,000 blocks per phase, 14 phases (0–13), phase 13 runs to the cap |
| 2026-12 | Masternode collateral **10,000 + 5,000 × phase** (max 75,000) |
| 2026-12 | Old collateral accepted **50 blocks** after a phase change, but **not paid** |
| 2026-12 | **Dev fee removed** |
| 2026-12 | **Minimum stake 1,000 BID** per input; stake age **2 hours** |
| 2026-12 | New spork keys; old keys no longer accepted |
| 2026-12 | Wallet shows the live price (CoinGecko, fallback Sharesbits), off with proxy/Tor |
| 2026-12 | "Powered by Chainnomy" in the wallets (logo + link to come) |
| 2026-12-18 | Premine split into 6 allocations (40/2/13/30/10/5 %), each on its own address; 10% unlocked at launch, then 10% a year (525,600 blocks), enforced by consensus |
| 2026-12-18 | Testnet: same allocations with test keys, "year" = 1,440 blocks so releases can be tested |
| 2026-12-18 | No masternode for a block → masternode share not created (client: "zero reward or not created") |
| 2026-12-18 | Keep the 1-year collateral lock (client). **Open:** conflicts with collateral rising every ~35 days; proposed: lock 1 year but allow moving at a phase change. Also 262,800 blocks = 6 months at 60 s, needs 525,600 |
| 2026-12-18 | Fees after the cap: masternodes 60%, stakers 20%, team wallet 20% (client). **Open:** which team address; only after the cap or from launch |
| 2026-12 | Source stays private until the PoW phase ends; pushed only to the private repo `mahadi0406/blockidcoin-core` |

## Open (waiting on the client)
- Pre-register window before a phase change (yes/no, length)
- 1-year collateral lock (keep/remove)
- Income after the 500M cap (fees)
- Vesting list, seed IPs, logo/splash, Chainnomy assets
| 2026-12-19 | Fee split 60% MN / 20% stakers / 20% team applies **from launch** (client). Chainnomy link https://chainnomy.com. Explorer domain bidexplorer.chainnomy.com. Team address still open |
| 2026-12-25 | Client sent the 6 allocation addresses + team fee address `GePTNHFcHVDiPpYtfTQTrekCFsAdGJ5x3M` (all checked: valid BID mainnet addresses). Fee split coded: in every PoS block the coinbase pays 20% staker, 20% team, 60% the masternode paid in that block (no masternode → its 60% not created). PoW blocks (2–1000): fees to the miner as before. After the 500M cap (~50 years) no masternode is paid in the block, so its 60% would be burned: needs an upgrade then |
| 2026-12-26 | PoW blocks 2–1000 never publicly mined (client): consensus rule, each PoW block must pay the client's 10 dev addresses in turn (`vPoWAddresses`, `bad-cb-pow-payee`). Client generates the 10 addresses. Mainnet list empty until then: nodes refuse to mine blocks 2–1000 |
| 2026-12-26 | Client sent the 10 PoW dev addresses (all valid mainnet addresses); in `vPoWAddresses` |
| 2026-12-29 | AI wallet assistant added (Phase 2). ID/KYC + AI ID check removed for now: not needed for launch, ask the client again after launch |

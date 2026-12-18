# BID 3.0: what the client must send

| # | Item | Why it's needed | Where it goes |
|---|---|---|---|
| 1 | **6 allocation addresses** (client wants the 3.0 wallet first; same address format as the old BID wallet, so the old wallet works too) (Core team, Advisors, Marketing & Publicity, Blockchain Support, Community growth, Partnerships). Amounts and yearly schedule are already coded | **Mainnet can't mine block 1 without them** | `src/chainparams.cpp` → mainnet `BuildVesting({...})`, the empty `""` fields |
| 2 | ✅ Seed IPs received and added: 155.138.149.22, 199.247.1.227, 104.156.233.29 (BSEED-01..03) | done | `chainparams.cpp` vSeeds + `chainparamsseeds.h` |
| 3 | Fee rule after the cap ✅ 60% MN / 20% stakers / 20% team. **Still need:** team address + only after cap or from launch? | Not coded yet | `src/main.cpp`, `masternode-payments.cpp` |
| 4 | **Collateral pre-register window**: yes/no (e.g. 1 day = 1440 blocks before a phase change) | Lets owners prepare the next collateral early | `src/main.h` `BID_MN_PREREGISTER_BLOCKS` (now 0) |
| 5 | ✅ 1-year lock kept: 525,600 blocks from launch (testnet 1,440). It unlocks by itself 50 blocks after a phase change (old amount stops being collateral) | done | `chainparams.cpp` `nCollateralMaturity*` |
| 6 | ~~BID logo + splash image~~ ✅ received 2026-12-18 | Wallet branding | done |
| 7 | Chainnomy logo ✅ received · **link still needed** (footer is ready: set `CHAINNOMY_URL` in `navmenuwidget.cpp`) | "Powered by Chainnomy" in wallets and footers | splash + about screens |

## Ready message for the client
> Hi, BID 3.0 core is almost done. To finish, please send:
> 1) Vesting list: address, amount, unlock date for the 5M premine (must total 5,000,000)
> 2) 3 server IPs for the seed nodes
> 3) What stakers/masternodes earn after max supply (fee rule)
> 4) Collateral pre-register window: yes or no?
> 5) Keep the 1-year collateral lock: yes or no?
> 6) BID logo + splash image
> 7) Chainnomy logo + link
> Thanks!

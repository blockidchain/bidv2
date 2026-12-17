# BID 3.0: what the client must send

| # | Item | Why it's needed | Where it goes |
|---|---|---|---|
| 1 | **Vesting list**: address, amount, unlock (date or block) for the 5,000,000 BID premine | **Mainnet can't mine block 1 without it.** Amounts must add up to exactly 5,000,000 | `src/chainparams.cpp` → mainnet `consensus.vVesting` |
| 2 | **3 seed node server IPs** (VPS, open port 8351) | New wallets find the network through them | `src/chainparams.cpp` → `vSeeds` (+ `chainparamsseeds.h`) |
| 3 | **Fee rule after the 500M cap**: what stakers/masternodes earn when block rewards end | Defines income after the cap (~50 years away, but must be stated) | `src/main.cpp` GetBlockValue / payments |
| 4 | **Collateral pre-register window**: yes/no (e.g. 1 day = 1440 blocks before a phase change) | Lets owners prepare the next collateral early | `src/main.h` `BID_MN_PREREGISTER_BLOCKS` (now 0) |
| 5 | **1-year collateral lock**: keep or remove | Old BID rule: collateral-sized outputs younger than 1 year can't be spent normally (from block 650,000) | `src/chainparams.cpp` `nCollateralMaturity*`, `src/wallet/wallet.cpp` |
| 6 | **BID logo + splash image** (PNG/SVG, high resolution) | Wallet branding | `src/qt/blockidcoin/res/img/` |
| 7 | **Chainnomy logo + link** | "Powered by Chainnomy" in wallets and footers | splash + about screens |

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

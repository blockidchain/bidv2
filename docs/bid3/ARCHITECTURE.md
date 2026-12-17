# BID 3.0: architecture

```
 chainparams.cpp  ──►  consensus/params.h (Consensus::Params: cap, vesting table, min stake, spork keys, heights)
        │
        ▼
 main.h / main.cpp  ── reward schedule, cap, vesting, collateral rules (the consensus core)
        │
        ├──► miner.cpp ............ builds blocks (block 1 = premine table)
        ├──► kernel.cpp ........... PoS check (min stake per input)
        ├──► masternode*.cpp ...... collateral checks, payment queue, payments in blocks
        ├──► activemasternode.cpp . local masternode start
        ├──► wallet/wallet.cpp .... which coins are spendable / stakeable / collateral
        ├──► rpc/blockchain.cpp ... getsupplyinfo
        └──► qt/ .................. wallet screens (price, theme, coin control, MN info)
```

## Key files
| File | Role |
|---|---|
| `src/chainparams.cpp` | Genesis, magic, ports, seeds, spork keys, `nMaxMoneyOut` 500M, `vVesting`, `nMinStakeAmount`, PoW/PoS heights (mainnet, testnet, regtest) |
| `src/chainparamsbase.cpp` | RPC ports 8352 / 18352 |
| `src/consensus/params.h` | `VestingOutput{address, nAmount, nUnlockHeight}`, `vVesting`, `nMinStakeAmount` |
| `src/main.h` | Phase + collateral helpers: `GetBIDPhase`, `GetMNCollateral`, `GetMNCollateralMin`, `IsMNCollateralPayable` (exact current), `IsMNCollateralAccepted` (current, h−50 grace, pre-register) |
| `src/main.cpp` | `BID_TOTAL_REWARD[14]`, `BID_STAKE_REWARD[14]`, `GetBlockValue` (min(scheduled, cap − issued)), `GetBIDIssuedThrough` (deterministic issuance), `GetMasternodePayment`, premine/vesting functions, vesting check in `CheckTxInputs`, premine check in `ConnectBlock` |
| `src/miner.cpp` | Block 1 coinbase = premine outputs |
| `src/kernel.cpp` | `CheckProofOfStake` rejects stake inputs below the minimum |
| `src/masternode.cpp/.h` | Caches `nCollateralValue`; `Check()` marks a node spent when its collateral isn't accepted any more |
| `src/masternodeman.cpp` | Payment queue / current winner skip nodes that aren't payable |
| `src/masternode-payments.cpp` | `IsBlockValueValid` (minted ≤ expected), `FillBlockPayee` (masternode output only when > 0; no budget, no dev output) |
| `src/activemasternode.cpp` | Finds a valid collateral for the local node |
| `src/wallet/wallet.cpp/.h` | Skips vesting-locked and below-minimum coins for staking, treats accepted collateral as locked, stake split defaults |
| `src/rpc/blockchain.cpp`, `server.cpp/.h` | `getsupplyinfo` |
| `src/qt/blockidcoin/topbar.*`, `forms/topbar.ui` | Live price + theme button |
| `src/qt/blockidcoin/res/css/style_dark.css`, `dashboardwidget.cpp` | Electric blue theme |
| `src/qt/coincontroldialog.*` | Select by amount |
| `src/qt/blockidcoin/masternodeswidget.cpp`, `masternodewizarddialog.cpp`, `coldstakingwidget.cpp` | Collateral / min-stake info, wizard amount |
| `src/qt/transactionrecord.cpp`, `transactiontablemodel.cpp` | MN reward = last output; "Mined" label |
| `src/qt/blockidcoin/splash.cpp` | Version + "Powered by Chainnomy" |
| `configure.ac` | Version 3.0.0, copyright 2026 |

## How the rules connect
- **Reward of block h** = `GetBlockValue(h)`: the scheduled amount for h's phase, but never more than `500M − GetBIDIssuedThrough(h−1)`. Issuance is calculated from the schedule (not from the UTXO set), so every node gets the same answer.
- **Staker / masternode split** = `GetMasternodePayment`: the masternode gets total − staker; on the final partial block both are scaled down.
- **Vesting**: block 1's coinbase must equal `vVesting` exactly (ConnectBlock). Spending output *n* of block 1 before `vVesting[n].nUnlockHeight` fails in `CheckTxInputs`. The wallet hides those coins from spending and staking.
- **Collateral**: phase = min((h−1)/50000, 13); collateral = 10,000 + 5,000 × phase. Accepted (can stay in the list) = current, or the previous phase's amount for 50 blocks. Payable = current only.

## Networks
| | Mainnet | Testnet | Regtest |
|---|---|---|---|
| Magic | b1 d3 7c e5 | b2 d4 7d e6 | aa … |
| P2P / RPC | 8351 / 8352 | 18351 / 18352 | 8552 |
| Last PoW | 1000 | 1000 | 250 |
| Premine | client list (empty now) | test keys | test keys (2M/2M/1M) |
| Addresses | start with R | start with X | X |

## Outside this repo (`~/Sites/bid-build`)
Dockerfiles, build/test scripts, release scripts, `supply-api.py`, `check/rewards_check.cpp` (proves the schedule sums to 500M), `regtest-keys.txt`, `keys/` (spork private keys: secret).

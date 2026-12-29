# BID 3.0: features

## Chain
- **Fresh chain**: new genesis (`00000d5f…d35030`, time 1766000000), new network magic, so old BID 2.x nodes can't connect.
- **Block time** 1 minute. **PoW** blocks 2–1000 (Quark), then **PoS**.
- **Ports**: mainnet P2P 8351 / RPC 8352 · testnet 18351 / 18352.
- **Max supply: 500,000,000 BID**, enforced by consensus. Reached at block **26,418,514**; the last block pays only what is left (pro rata).

## Rewards (per block)
| Blocks | Total | Staker | Masternode |
|---|---|---|---|
| 1 | 5,000,000 premine (vesting) | – | – |
| 2–1000 | 250 PoW | – | – |
| Phase 0 (1001–50,000) | 10 | 0.75 | 9.25 |
| each next phase (50,000 blocks ≈ 35 days) | +5% | +0.5% | rest |
| Phase 13 (650,001 → cap) | 18.85649142 | 0.80023965 | 18.05625177 |

- No masternode paid that block → **the masternode share is not created**; the staker gets only its own share. Consensus rejects a block that mints more (`bad-cs-no-mn-share`). Unminted shares are never issued later, so real supply can end below 500M.
- `getsupplyinfo`: `totalsupply` = coins that really exist; `scheduledissuance` = what the schedule allowed so far.
- **Dev fee removed.**

## Premine + vesting (blockchain-enforced)
- 5,000,000 BID in block 1, split into **6 allocation addresses**: Core team 40% (2,000,000) · Blockchain Support 30% (1,500,000) · Marketing & Publicity 13% (650,000) · Community growth 10% (500,000) · Partnerships 5% (250,000) · Advisors 2% (100,000).
- Each allocation is **10 outputs**: 10% unlocked at launch, then 10% every year (525,600 blocks ≈ 365 days) → 60 outputs in block 1. Total unlocked at launch: 500,000; then +500,000 a year.
- Block 1 must pay exactly this table (`bad-premine`). Spending a part before its unlock block is rejected by every node (`bad-txns-vesting-locked`); the wallet won't spend or stake it either.
- `getsupplyinfo` shows `premine_txid`, each allocation (address, total, unlocked, locked, next unlock block + amount) and every output (txid:vout, unlock block, locked).
- Supply API: `/api/supply`, `/api/supply/{total,circulating,max,locked}`, `/api/allocations`, `/api/vesting` (for the transparency dashboard).

## Masternodes
- **Collateral by phase**: 10,000 BID in phase 0, +5,000 each phase, up to **75,000** (phase 13).
- After a phase change, the old collateral is still accepted for **50 blocks (grace) but not paid**. Owners must move to the new amount.
- Optional pre-register window (`BID_MN_PREREGISTER_BLOCKS`, now 0: waiting for the client).
- Payment queue skips nodes whose collateral isn't the current amount.

## Staking
- **Minimum 1,000 BID per stake input** (consensus + wallet). Stake age 2 hours, depth 100.
- Stake split: off by default (client, 2026-12-29); `setstakesplitthreshold` (min 1,100) turns it on.
- Cold staking (P2CS) as in PIVX.

## Sporks
- **New spork keys** for mainnet and testnet; the old keys are rejected. Private keys are kept off the repo (`~/Sites/bid-build/keys/`).

## RPC / API
- `getsupplyinfo`: height, maxsupply, totalsupply, lockedvesting, circulatingsupply, vesting list.
- `~/Sites/bid-build/supply-api.py`: HTTP `/api/supply`, `/total`, `/circulating`, `/max` for CoinGecko / CMC / the explorer.

## Wallet (Qt)
- Version **3.0.0**, copyright 2026, "Powered by Chainnomy" on the splash.
- **Live BID price** in the top bar (CoinGecko `blockidcoin`, fallback Sharesbits ticker BIDUSDT). Off with `-showprice=0`, and off by default with `-proxy` / `-onion`.
- **Electric blue dark theme** + theme switch button (Light / Electric Blue).
- **Coin Control → select by amount** (less than / greater than / equal to).
- Masternodes page shows the collateral now and the next phase; cold staking page shows the 1,000 BID minimum.
- Transaction list: "Mined" (PoW), stake, masternode reward.

## Testnet / regtest
- Testnet uses the same heights as mainnet and a test premine (test keys).
- Regtest: last PoW 250, premine 2M / 2M (unlock 400) / 1M (unlock 600) with keys in `~/Sites/bid-build/regtest-keys.txt`.

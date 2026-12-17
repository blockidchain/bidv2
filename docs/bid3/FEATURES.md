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

- No masternode paid that block → the staker gets the whole reward.
- **Dev fee removed.**

## Premine + vesting
- Block 1 pays exactly the vesting table (address, amount, unlock height): **5,000,000 BID total**, checked by consensus (`bad-premine`).
- Locked outputs can't be spent or staked before their unlock height (`bad-txns-vesting-locked`).

## Masternodes
- **Collateral by phase**: 10,000 BID in phase 0, +5,000 each phase, up to **75,000** (phase 13).
- After a phase change, the old collateral is still accepted for **50 blocks (grace) but not paid**. Owners must move to the new amount.
- Optional pre-register window (`BID_MN_PREREGISTER_BLOCKS`, now 0: waiting for the client).
- Payment queue skips nodes whose collateral isn't the current amount.

## Staking
- **Minimum 1,000 BID per stake input** (consensus + wallet). Stake age 2 hours, depth 100.
- Stake split defaults: threshold 2,000, minimum split 1,100.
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

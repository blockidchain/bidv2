# CLAUDE.md: BLOCKIDCOIN (BID) 3.0

Read this first in every session. Then open `docs/bid3/STATUS.md` to see where the work stands.

## The project in short
- **BID 3.0** is a fresh chain (new genesis) for client **Sharesbits**. Delivery: **Dec 25, 2026**.
- Base code: **PIVX 4.x fork** (old repo `blockidchain/bidv2`). PoW for blocks 2–1000 (Quark hash), then **PoS + masternodes**, cold staking (P2CS).
- Changes vs BID 2.x: reward schedule up to a **500M cap**, a **5M premine with vesting**, **phased masternode collateral**, no dev fee, **1,000 BID minimum stake**, new spork keys, and wallet UI updates.

## Docs (keep them up to date)
| File | What it holds |
|---|---|
| [docs/bid3/STATUS.md](docs/bid3/STATUS.md) | Done / missing / next step. **Update it at the end of every session.** |
| [docs/bid3/CLIENT-NEEDS.md](docs/bid3/CLIENT-NEEDS.md) | What the client still has to send, where it goes in the code, ready message |
| [docs/bid3/FEATURES.md](docs/bid3/FEATURES.md) | Every BID 3.0 feature in plain words |
| [docs/bid3/ARCHITECTURE.md](docs/bid3/ARCHITECTURE.md) | How the code fits together, file by file |
| [docs/bid3/BUILD-TEST.md](docs/bid3/BUILD-TEST.md) | Build, test, run the wallet, release builds |
| [docs/bid3/DECISIONS.md](docs/bid3/DECISIONS.md) | Rules agreed with the client: don't change them without asking |

## Working rules
- **Claude writes the code; the developer runs the builds and tests** (long Docker builds) from the commands in BUILD-TEST.md and sends back the output.
- The developer wants **short, simple answers** and ready-to-send client messages.
- Work on branch **`bid-3.0`**. Push only to the remote **`core`**: `git push core bid-3.0:main` (private repo `mahadi0406/blockidcoin-core`).
  The remote `origin` (old public repo) has push disabled on purpose: don't publish the source before the PoW phase ends.
- **Never commit secrets.** The spork private keys are in `~/Sites/bid-build/keys/` (outside this repo). Don't copy them into any file, doc or message.
- Build tools and test scripts live in **`~/Sites/bid-build`**, outside this repo: Dockerfiles, `build.sh`, `build-gui.sh`, `test_regtest.sh`, `release/`, `supply-api.py`, `check/rewards_check.cpp`, `regtest-keys.txt` (test-only keys).
- Consensus changes (rewards, cap, vesting, collateral) must keep `check/rewards_check.cpp` at **ALL OK** and the regtest scenario passing.
- Builds are Docker on an arm64 Mac (Ubuntu 20.04 images `bid-build`, `bid-build-gui`, `bid-gui-vnc2`). A native Mac build needs boost 1.76, which brew doesn't have, so use Docker.

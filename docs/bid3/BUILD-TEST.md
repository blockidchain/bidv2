# BID 3.0: build, test, run

Everything runs in Docker (Docker Desktop on the Mac). Tools are in `~/Sites/bid-build`.

## Docker images (build once)
```bash
cd ~/Sites/bid-build
docker build -t bid-build .                                   # daemon build image
docker build -t bid-build-gui gui                              # + Qt5
docker build -t bid-gui-vnc2 -f gui/Dockerfile.vnc2 gui        # wallet viewer (Xvfb + x11vnc + xdotool)
```

## 1. Build the node (blockidcoind, blockidcoin-cli)
```bash
docker run --rm -v ~/Sites/blockidcoin:/repo:ro -v bid-src:/build -v ~/Sites/bid-build:/tools bid-build bash /tools/build.sh 2>&1 | tail -5
```
✅ Ends by listing `src/blockidcoind` and `src/blockidcoin-cli`.

## 2. Regtest test (premine, vesting, PoW, PoS, supply)
```bash
docker run --rm -v bid-src:/build -v ~/Sites/bid-build:/tools bid-build bash /tools/test_regtest.sh
```
✅ Expected:
- block 1 = 2000000 / 2000000 / 1000000
- PoW blocks pay 250
- `getsupplyinfo` shows locked vesting
- spend before 400 → **rejected** `bad-txns-vesting-locked`
- PoS blocks are made
- spend after 401 → returns a **txid**

## 3. Reward math check (no Docker needed)
```bash
cd ~/Sites/bid-build/check && c++ -O2 -o rewards_check rewards_check.cpp && ./rewards_check
```
✅ `ALL OK`: the total is exactly 500,000,000 at block 26,418,514.

## 4. Build the wallet (Qt)
```bash
docker run --rm -v ~/Sites/blockidcoin:/repo:ro -v bid-gui-src:/build -v ~/Sites/bid-build:/tools bid-build-gui bash /tools/build-gui.sh 2>&1 | tail -3
```

## 5. Open the wallet (VNC)
```bash
docker rm -f bidqt; docker run --rm -d --name bidqt -p 5900:5900 -v bid-gui-src:/build bid-gui-vnc2 sh -c 'Xvfb :1 -screen 0 1366x850x24 & sleep 2; x11vnc -display :1 -passwd bid123 -forever -quiet & DISPLAY=:1 /build/src/qt/blockidcoin-qt -regtest -datadir=/tmp -choosedatadir=0'
open vnc://localhost:5900     # password bid123
```
Check: splash "v3.0.0 · Powered by Chainnomy", price in the top bar, theme button, Coin Control → select by amount, Masternodes page collateral text, Cold staking minimum text.

## 6. Masternode test (2 nodes): still to do
Two regtest nodes in one container. Node A mines past PoW, sends the exact collateral to itself, and starts node B as a masternode. Then check:
- B is paid in PoS blocks
- across a phase boundary the old collateral is accepted for 50 blocks but not paid
(Phase length is 50,000 blocks; for a quick test, temporarily lower `BID_PHASE_BLOCKS` in a local copy only. Never commit that.)

## 7. Release builds
```bash
cd ~/Sites/bid-build/release && docker build -t bid-release .
docker run --rm -v ~/Sites/blockidcoin:/repo:ro -v ~/Sites/bid-build/out:/out -v $PWD/build-release.sh:/b.sh bid-release bash /b.sh win     # or: linux
bash ~/Sites/bid-build/release/build-mac.sh      # native on the Mac (old Qt may fail on Apple Silicon)
```
Output: `~/Sites/bid-build/out/blockidcoin-3.0.0-<os>.zip`. The first run builds all dependencies (1–2 hours).

## 8. Supply API (explorer server, next to a synced node)
```bash
BID_CLI=/path/to/blockidcoin-cli python3 supply-api.py      # port 8360: /api/supply, /api/supply/total, /circulating, /max
```

## Known Docker problems
- `RWLayer … unexpectedly nil`, or a container killed with exit 137 → restart Docker Desktop and give it more memory (Settings → Resources, 8 GB+).
- "name already in use" → `docker rm -f bidqt`.
- A native Mac build fails: brew has no boost@1.76. Use Docker.

## Push
```bash
cd ~/Sites/blockidcoin && git push core bid-3.0:main
```

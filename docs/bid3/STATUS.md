# BID 3.0: status

Last update: **2026-12-19**. Overall: **~80%** (coding almost done; waiting on client data + testing + release builds).

## Steps
| # | Step | State |
|---|---|---|
| 1 | Chain rules: rewards, 500M cap, premine + vesting, collateral phases, min stake, dev fee removed | ✅ Done |
| 2 | Regtest testing | 🟡 Mostly. 2026-12-19 build OK + full regtest pass: premine, PoW 250, vesting lock until 400 then spendable, 150 PoS blocks, no-MN gap = PoS blocks × 9.25 exact. 2026-12-19 **2-node masternode test passes** (`~/Sites/bid-build/test_mn.sh`): MN ENABLED, paid 9.25 in 30/30 PoS blocks, supply +10/block. Fixed: pings from PRE_ENABLED masternodes were dropped, so a new MN could never become ENABLED on other nodes (bug from BID 2.0; upstream fix). Phase-boundary (grace 50 blocks) test still to do |
| 3 | New genesis, network ID, ports, spork keys, testnet | ✅ Done (seed IPs missing) |
| 4 | Wallet (Qt) | ✅ Code + branding done: v3.0.0, live price, electric blue theme + theme button, Coin Control by amount, collateral/min-stake info, **new BID logo/app icons (png/ico/icns), new splash with "Powered by Chainnomy"**. Not compiled yet |
| 5 | Release builds Windows / Linux / Mac | ❌ Scripts written (`~/Sites/bid-build/release/`), not run yet |
| 6 | Testnet run with real servers | ❌ |
| 7 | Explorer + supply API (`supply-api.py`) on a server | ❌ API written, not deployed |
| 8 | Mainnet launch: seeds, mine block 1 (premine), PoW 1000 blocks, PoS | ❌ Needs the client's data |

## Last changes (compiled + regtest passed 2026-12-19; Qt wallet build not yet)
- 2026-12-16: "DEV Reward" label → "Mined"; wallet treats old-phase collateral as collateral during grace; masternode wizard uses the next block's collateral; copyright 2026; "Powered by Chainnomy" on the splash.
- **Run BUILD-TEST.md steps 1–3 to confirm they compile.**

## Missing
**From the client** (details in CLIENT-NEEDS.md): vesting list · 3 seed IPs · fee rule after the cap · pre-register window yes/no · 1-year collateral lock keep/remove · Chainnomy **link** (logos received 2026-12-18).

**Our side**
1. Compile + run the regtest test with the latest code
2. 2-node masternode test: payment goes to the MN; collateral change at a phase boundary (grace 50 blocks)
3. Visual check of the wallet in VNC
4. Release builds (Windows, Linux, Mac)
5. Testnet on servers, explorer, supply API
6. Put the client data into `src/chainparams.cpp` (vesting, seeds) and `src/main.h` (pre-register) when it arrives

## Branding (2026-12-18)
Client artwork is in `~/Sites/bid-build/brand/` (BID logo, splash, Chainnomy logo/banner/icon). `make_brand.py` regenerates every wallet image from it:
`cd ~/Sites/bid-build/brand && python3 make_brand.py ~/Sites/blockidcoin` (then rebuild the icns with iconutil, see BUILD-TEST.md).
Old `share/pixmaps/*.xpm` (Linux packaging only) still show the old logo.

## Vesting (2026-12-18)
Allocation table + yearly releases coded (`BuildVesting` in chainparams.cpp). Mainnet only needs the 6 addresses. Testnet uses test keys in `~/Sites/bid-build/testnet-vesting-keys.txt` (secret: test only). `getsupplyinfo` + supply API expose allocations and vesting. **Next: transparency dashboard page (website + explorer).**

## No-masternode rule (2026-12-18)
Coded: no masternode paid → MN share not created (`masternode-payments.cpp` FillBlockPayee + `main.cpp` ConnectBlock `bad-cs-no-mn-share`); `getsupplyinfo` totalsupply now = real coins (nMoneySupply). `test_regtest.sh` prints the gap (should be PoS blocks × 9.25). Not compiled yet.

## Seeds + collateral lock (2026-12-18)
Seed IPs in vSeeds + fixed seeds (mainnet 8351, testnet 18351). 1-year lock: 525,600 blocks from launch (wallet rule, not consensus). Note: the Advisors launch part is 10,000 BID = phase-0 collateral, so the wallet treats it as collateral-sized until phase 1.

## Smart features (2026-12-19, wallet only, no consensus change)
- **Masternode monitor** (`qt/blockidcoin/mnmonitor.*`): every minute checks this wallet's masternodes; popup when one is offline / not ENABLED, has not pinged for 40+ min (dropped at 120), or its collateral won't match the next phase within ~1 day. Tested in the GUI.
- **Scam warning** (`qt/blockidcoin/sendguard.*`): risk score before the confirm screen: scam list (built-in + `<datadir>/scam-addresses.txt`) +100, look-alike of a used address +60, never-used address +25, >50%/>90% of balance +20/+35. 30+ asks "Send anyway?". Tested in the GUI (HIGH risk, cancel works).
- Rule-based (no AI model inside the wallet). The built-in scam list is empty: the team fills `BUILTIN_SCAM_ADDRESSES`.

## AI wallet assistant (2026-12-29, wallet + server, no consensus change)
- Wallet: new **Assistant** page in the menu (`qt/blockidcoin/assistantwidget.*`). Chat + quick questions (not staking? masternode OK? explain my last error, how to send).
- With "Share wallet status" (on by default, can be turned off): sync, connections, phase, staking state + stakeable outputs, balances, own masternode states, last 5 error messages. Addresses, keys and IPs are removed in the wallet and again on the server.
- Online answers: `https://bidexplorer.chainnomy.com/api/assistant` → `/opt/bid-assistant/assistant-api.py` (systemd `bid-assistant`, 127.0.0.1:8361, Claude API). Knowledge base `contrib/assistant/bid-knowledge.md` (copy to `/opt/bid-assistant/` after edits, restart). Limits: 20 questions / IP / 10 min, 3,000 / day.
- **Needs the Claude API key** in `/etc/bid-assistant.env` (`ANTHROPIC_API_KEY=`), then `systemctl restart bid-assistant`. Until then (or offline) the wallet answers from its built-in help, using the wallet status for staking.
- `-assistanturl=<url>` changes the service, `-assistanturl=0` = built-in help only.

## Transparency dashboard + guides (2026-12-29)
- Live on the explorer: https://bidexplorer.chainnomy.com/transparency/ (supply, premine allocations, full vesting list, reward/collateral table; reads /api/supply every minute) and https://bidexplorer.chainnomy.com/guides/ (staking, masternode).
- Source: `contrib/explorer-pages/` → copy to `/var/www/bidexplorer/` on the explorer server (nginx serves /transparency/ and /guides/ from there).

## Next step
Developer runs BUILD-TEST.md steps 1–4 and sends the output. Meanwhile, send the client the message in CLIENT-NEEDS.md.

## Other client work queued after BID
- "Powered by Chainnomy" on all projects/wallets/footers (needs logo + link).
- **Equiti (EQT)**: own network + explorer, plus tokens on ETH/BNB/Polygon (same address), Solana, Tron. Quote given: $5,900 (tokens $900, network + explorer $2,800, bridge $2,200). Starts after BID.

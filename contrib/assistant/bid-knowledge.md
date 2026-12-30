# BID (BlockID Coin) 3.0 – facts for the wallet assistant

## The network
- Coin: BID. Fresh chain launched December 2026 (BID 3.0). Old BID 2.x wallets and coins do not work on it.
- Block every 1 minute. Blocks 2–1000 are PoW, mined only by the BID team (paid to 10 team addresses by a network rule; nobody else can mine them). From block 1001: Proof of Stake + masternodes.
- Max supply 500,000,000 BID, enforced by every node.
- Ports: P2P 8351, RPC 8352 (testnet 18351 / 18352).
- Website: https://blockidcoin.com · Explorer: https://bidexplorer.chainnomy.com · "Powered by Chainnomy" (https://chainnomy.com).
- Supply API: https://bidexplorer.chainnomy.com/api/supply (also /api/supply/total, /circulating, /max, /locked, /api/allocations, /api/vesting).
- Data folder: Windows `%APPDATA%\BID`, Linux `~/.blockidcoin`, Mac `~/Library/Application Support/BID`. Config file `blockidcoin.conf`, masternode list `masternode.conf`, log `debug.log`.

## Premine and vesting
- Block 1: 5,000,000 BID in 6 allocations: Core team 40%, Blockchain Support 30%, Marketing & Publicity 13%, Community growth 10%, Partnerships 5%, Advisors 2%.
- Each allocation: 10% unlocked at launch, then 10% every year (525,600 blocks). Locked parts can't be spent or staked; every node rejects it.
- Anyone can check the allocations on the explorer or with `getsupplyinfo`.

## Block rewards (Proof of Stake)
- 50,000 blocks per phase (about 35 days), phases 0–13.
- Phase 0 (blocks 1001–50,000): 10 BID per block = 0.75 to the staker + 9.25 to the masternode paid in that block.
- Each next phase: total +5%, staker +0.5%, masternode gets the rest. Phase 13 (from block 650,001 to the cap): 18.856 total, staker 0.800, masternode 18.056.
- If no masternode is paid in a block, the masternode share is not created (the staker still gets its part).
- Transaction fees in every PoS block: 20% to the staker, 20% to the BID team fee address, 60% to the masternode paid in that block.
- No dev fee.

## Staking
- Each coin output (UTXO) must be at least 1,000 BID to stake. Smaller outputs do not stake.
- An output must be 100 blocks deep (about 100 minutes) before it can stake. New PoS/masternode rewards mature after 90 blocks.
- Requirements: wallet fully synced, connected to peers, wallet unlocked (at least "for staking only"), `staking=1` (default on), stakeable outputs of 1,000+ BID that are mature.
- How to start: Settings/top bar → unlock the wallet "for staking only" with the passphrase. The top bar shows the staking status.
- Small outputs: send coins to yourself (one of your own addresses) in one amount of 1,000+ BID to make a stakeable output.
- Stake split: OFF by default (a staked output stays one output). To turn it on: `setstakesplitthreshold <amount>` (minimum 1,100); `setstakesplitthreshold 0` turns it off again.
- Cold staking (P2CS): delegate coins to a staker (e.g. a VPS) while keeping them in your own wallet. Owner wallet: Cold Staking page in the menu (or the Cold Staking button in the top bar) → Delegate to the staker's S... address (from `getnewstakingaddress` on the VPS), 1,000+ BID. Staker: `staking=1`, `coldstaking=1`, wallet unlocked for staking, then `delegatoradd <owner G... address>`. Check with `listcoldutxos` and `getstakingstatus`.
- Top bar buttons open blockidcoin.conf (Wallet Conf) and masternode.conf (Masternode Conf).
- Check with the console command `getstakingstatus` (fields: staking_status, walletunlocked, haveconnections, mnsync, stakeablecoins, stakingbalance).
- Staking rewards are random: more stakeable coins = more frequent rewards. 0.75 BID per staked block in phase 0 (+ 20% of fees).

## Masternodes
- Collateral: exactly 10,000 BID in phase 0, +5,000 each phase, max 75,000 BID (phase 13). Collateral must be one single output of the exact amount.
- After a phase change, the old collateral is still accepted for 50 blocks but is not paid; the owner must move to a new output of the new amount. The wallet warns about a day before.
- New collateral is locked by the wallet for 1 year (525,600 blocks) from launch.
- Needs a VPS with a fixed public IP, port 8351 open, running `blockidcoind`.
- Setup (cold wallet + VPS):
  1. In the wallet, send exactly the collateral amount to a new address of your own (one transaction). Wait 15+ confirmations.
  2. Console: `createmasternodekey` → the masternode private key. `getmasternodeoutputs` → txhash and output index of the collateral.
  3. On the VPS `blockidcoin.conf`: `rpcuser=...`, `rpcpassword=...`, `listen=1`, `server=1`, `daemon=1`, `externalip=<VPS IP>`, `masternode=1`, `masternodeprivkey=<key>`, `masternodeaddr=<VPS IP>:8351`. Start `blockidcoind` and let it sync.
  4. In the wallet's `masternode.conf` add one line: `<alias> <VPS IP>:8351 <masternodeprivkey> <txhash> <output index>`. Restart the wallet.
  5. Masternodes page → start the node (or console `startmasternode alias false <alias>`). Status should become ENABLED after a few minutes (first ACTIVE / PRE_ENABLED).
- Or use the wallet's masternode wizard on the Masternodes page.
- Check: VPS `blockidcoin-cli getmasternodestatus`; wallet `listmasternodes`. The wallet's masternode monitor warns when a node is offline or has not pinged for 40+ minutes (dropped after 120).
- Common problems: collateral not exactly the phase amount; port 8351 closed on the VPS; wrong IP or key in masternode.conf; VPS not synced; wallet not synced when starting; collateral spent or moved; not restarted after editing masternode.conf.

## Sending and receiving
- Receive: Receive page → copy your address (BID mainnet addresses start with "G").
- Send: Send page → paste the address, amount, Send, confirm. Fees are small and automatic (can be customized).
- The wallet's scam check scores each send: known scam address, look-alike of an address you used, never-used address, sending most of your balance. A high score asks "Send anyway?". Always check the full address.
- A transaction can't be reversed. Locked vesting coins and masternode collateral can't be sent (unlock the collateral in coin control only if you want to stop the masternode).
- Confirmations: 1 block per minute; exchanges usually want 10–60.

## Wallet safety
- Encrypt the wallet (Settings → Encrypt wallet) and keep the passphrase safe: it can't be recovered.
- Back up `wallet.dat` (Settings → Backup wallet) after encrypting and after creating addresses; keep copies offline.
- Never share wallet.dat, the passphrase, private keys (`dumpprivkey`) or masternode private keys. BID staff never ask for them.
- Only download the wallet from blockidcoin.com or the official GitHub releases.

## Sync and connection problems
- "Synchronizing": wait; the top bar shows progress. Needs peers on port 8351.
- No connections: check internet/firewall; the wallet finds the 3 BID seed nodes automatically. You can add `addnode=155.138.149.22:8351`, `addnode=199.247.1.227:8351`, `addnode=104.156.233.29:8351` to blockidcoin.conf.
- Stuck or forked: compare your block height with the explorer. If different, restart; if still stuck, Settings → Wallet repair → resync (deletes the block data and downloads it again) (or start with `-reindex`). This keeps your coins (they are in wallet.dat).
- "Wallet locked" errors when sending: unlock with the passphrase.
- Insufficient funds: part of the balance may be immature (recent rewards), locked (vesting/collateral), or unconfirmed.

## Common error messages
- `bad-txns-vesting-locked`: trying to spend premine coins before their unlock block.
- `bad-cs-...`, `bad-cb-...`: an invalid block (another node's problem or an old wallet version). Update the wallet.
- "Transaction amount too small" / "dust": increase the amount.
- "Insufficient funds": see above; check Coin Control.
- "Invalid BID address": a BID mainnet address starts with "G" and is 34 characters.
- "Masternode not in masternode list" / "Not capable masternode": the VPS is not running/synced, the IP/port is wrong, or the start was not sent; check getmasternodestatus on the VPS.
- "Collateral... must be exactly": the collateral is not the current phase amount or is not one single output.

## Prices and exchanges
- The top bar shows the live price (CoinGecko, fallback Sharesbits BIDUSDT). It is off when using a proxy/Tor.
- BID trades on Sharesbits. The assistant does not give investment advice.

#!/bin/bash
# BID 3.0 masternode installer for Ubuntu 20.04 / 22.04 / 24.04 (x86_64). Run as root on the VPS:
#
#   wget -qO bid-mn-install.sh https://raw.githubusercontent.com/blockidchain/bidv2/main/contrib/masternode/bid-mn-install.sh
#   sudo bash bid-mn-install.sh                     # new masternode (makes a masternode key if you don't give one)
#   sudo bash bid-mn-install.sh -k MASTERNODE_KEY   # use the key from your wallet (createmasternodekey)
#   sudo bash bid-mn-install.sh --update            # update to the latest release, keeps the config
#   sudo bash bid-mn-install.sh --node              # plain node for an exchange / pool (wallet + RPC, no masternode)
#
# Options: -k KEY  masternode private key
#          -i IP   public IP of this VPS (found automatically if left out)
#          --update  only replace the binaries and restart
#          --node    no masternode; RPC on 127.0.0.1:8352 (add rpcallowip=OTHER_IP to reach it from another server)
set -euo pipefail

REPO="blockidchain/bidv2"
URL="https://github.com/$REPO/releases/latest/download"
PORT=8351
USR=bid
DATADIR=/home/$USR/.blockidcoin
CONF=$DATADIR/blockidcoin.conf
BIN=/usr/local/bin
SERVICE=blockidcoind
SEEDS="155.138.149.22 199.247.1.227 104.156.233.29 104.238.176.248"

KEY=""; IP=""; UPDATE=0; NODE=0
while [ $# -gt 0 ]; do
  case "$1" in
    -k) KEY="$2"; shift 2 ;;
    -i) IP="$2"; shift 2 ;;
    --update) UPDATE=1; shift ;;
    --node) NODE=1; shift ;;
    -h|--help) sed -n 2,14p "$0"; exit 0 ;;
    *) echo "Unknown option $1"; exit 1 ;;
  esac
done

say()  { echo -e "\e[1;32m==>\e[0m $*"; }
fail() { echo -e "\e[1;31mError:\e[0m $*"; exit 1; }
cli()  { sudo -u $USR $BIN/blockidcoin-cli -datadir=$DATADIR "$@"; }

[ "$(id -u)" = 0 ] || fail "run as root (sudo bash $0)"
[ "$(uname -m)" = x86_64 ] || fail "needs a 64-bit x86 VPS"
. /etc/os-release
[ "${ID:-}" = ubuntu ] || echo "Warning: tested on Ubuntu only ($PRETTY_NAME)"

install_binaries() {
  say "Downloading the latest BID release"
  apt-get update -qq && apt-get install -y -qq unzip curl ufw >/dev/null
  TMP=$(mktemp -d)
  curl -fsSL -o "$TMP/BID-Ubuntu-Daemon.zip" "$URL/BID-Ubuntu-Daemon.zip" || fail "download failed"
  curl -fsSL -o "$TMP/SHA256SUMS.txt" "$URL/SHA256SUMS.txt" || fail "checksum download failed"
  (cd "$TMP" && grep " BID-Ubuntu-Daemon.zip$" SHA256SUMS.txt | sha256sum -c --quiet -) || fail "checksum does not match, file not installed"
  unzip -qo "$TMP/BID-Ubuntu-Daemon.zip" -d "$TMP/bin"
  systemctl stop $SERVICE 2>/dev/null || true
  install -m 755 "$TMP"/bin/blockidcoind "$TMP"/bin/blockidcoin-cli $BIN/
  [ -f "$TMP/bin/blockidcoin-tx" ] && install -m 755 "$TMP/bin/blockidcoin-tx" $BIN/
  rm -rf "$TMP"
}

if [ $UPDATE = 1 ]; then
  [ -f $CONF ] || fail "no masternode found ($CONF missing). Run without --update first."
  install_binaries
  systemctl start $SERVICE
  say "Updated: $($BIN/blockidcoind -version | head -1)"
  exit 0
fi

[ -f $CONF ] && fail "$CONF already exists. Use --update to update, or remove it to reinstall."

if [ -z "$IP" ]; then
  IP=$(curl -4 -fsS https://api.ipify.org || curl -4 -fsS https://ifconfig.me || true)
fi
[[ "$IP" =~ ^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$ ]] || fail "could not find the public IPv4 address, run again with -i YOUR_IP"

install_binaries

# 2 GB swap on small VPS
if [ "$(free -m | awk '/Mem:/{print $2}')" -lt 2000 ] && ! swapon --show | grep -q .; then
  say "Adding 2 GB swap"
  fallocate -l 2G /swapfile && chmod 600 /swapfile && mkswap /swapfile >/dev/null && swapon /swapfile
  grep -q '^/swapfile' /etc/fstab || echo '/swapfile none swap sw 0 0' >> /etc/fstab
fi

id $USR >/dev/null 2>&1 || useradd -m -s /usr/sbin/nologin $USR
mkdir -p $DATADIR

RPCPASS=$(head -c 32 /dev/urandom | sha256sum | cut -c1-40)
{
  echo "rpcuser=bidrpc"
  echo "rpcpassword=$RPCPASS"
  echo "rpcallowip=127.0.0.1"
  echo "server=1"
  echo "listen=1"
  echo "daemon=0"
  echo "port=$PORT"
  echo "externalip=$IP"
  echo "maxconnections=64"
  echo "staking=0"
  for S in $SEEDS; do echo "addnode=$S:$PORT"; done
} > $CONF
chown -R $USR:$USR /home/$USR
chmod 600 $CONF

cat > /etc/systemd/system/$SERVICE.service <<EOF
[Unit]
Description=BID masternode
After=network-online.target
Wants=network-online.target

[Service]
User=$USR
Group=$USR
Type=simple
ExecStart=$BIN/blockidcoind -datadir=$DATADIR -conf=$CONF
ExecStop=$BIN/blockidcoin-cli -datadir=$DATADIR stop
Restart=on-failure
RestartSec=30
TimeoutStopSec=120

[Install]
WantedBy=multi-user.target
EOF
systemctl daemon-reload

say "Opening the firewall (SSH and BID port $PORT)"
ufw allow OpenSSH >/dev/null; ufw allow $PORT/tcp >/dev/null; ufw --force enable >/dev/null

if [ $NODE = 1 ]; then
  sed -i "s/^Description=BID masternode/Description=BID node/" /etc/systemd/system/$SERVICE.service; systemctl daemon-reload
  systemctl enable $SERVICE >/dev/null 2>&1; systemctl start $SERVICE
  for i in $(seq 1 60); do cli getblockcount >/dev/null 2>&1 && break; sleep 2; done
  echo; say "BID node installed: $IP:$PORT (RPC 127.0.0.1:8352, user bidrpc, password in $CONF)"
  echo "Back up the wallet: $DATADIR/wallet.dat"
  echo "To allow RPC from another server: add  rpcallowip=OTHER_IP  and  rpcbind=0.0.0.0  to $CONF,"
  echo "then: ufw allow from OTHER_IP to any port 8352 proto tcp && systemctl restart $SERVICE"
  exit 0
fi

if [ -z "$KEY" ]; then
  say "Making a masternode key"
  systemctl start $SERVICE
  for i in $(seq 1 30); do cli getblockcount >/dev/null 2>&1 && break; sleep 2; done
  KEY=$(cli createmasternodekey) || fail "could not make a masternode key"
  systemctl stop $SERVICE; sleep 5
fi
{ echo "masternode=1"; echo "masternodeprivkey=$KEY"; echo "masternodeaddr=$IP:$PORT"; } >> $CONF

systemctl enable $SERVICE >/dev/null 2>&1
systemctl start $SERVICE
say "Waiting for the node to start"
for i in $(seq 1 60); do cli getblockcount >/dev/null 2>&1 && break; sleep 2; done

echo
say "BID masternode installed: $IP:$PORT"
echo
echo "1) In your wallet, send EXACTLY the collateral (10,000 BID in phase 0, see the Masternodes page) to a new address of your own."
echo "   Wait for 15 confirmations. Get the txid and index with: getmasternodeoutputs (Tools > Debug console)."
echo "2) Add this line to masternode.conf in your wallet (Wallet > Masternode.conf), then restart the wallet:"
echo
echo "   MN1 $IP:$PORT $KEY COLLATERAL_TXID COLLATERAL_INDEX"
echo
echo "3) When the VPS is synced, click Start on the Masternodes page."
echo
echo "Check the VPS:  sudo -u $USR blockidcoin-cli -datadir=$DATADIR getblockcount"
echo "                sudo -u $USR blockidcoin-cli -datadir=$DATADIR getmasternodestatus"
echo "Update later:   sudo bash $0 --update"
echo
echo "Keep the masternode key private. It is also in $CONF."

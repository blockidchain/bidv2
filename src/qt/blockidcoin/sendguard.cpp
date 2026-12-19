// Copyright (c) 2026 The Blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "qt/blockidcoin/sendguard.h"

#include "base58.h"
#include "qt/walletmodel.h"
#include "script/standard.h"
#include "util.h"
#include "wallet/wallet.h"

#include <QObject>
#include <fstream>
#include <set>

// Known scam addresses (filled by the BID team; users can add more in <datadir>/scam-addresses.txt)
static const char* BUILTIN_SCAM_ADDRESSES[] = {nullptr};

QString SendRisk::level() const
{
    if (score >= 60) return QObject::tr("HIGH");
    if (score >= 30) return QObject::tr("MEDIUM");
    return QObject::tr("LOW");
}

static std::set<std::string> LoadScamList()
{
    std::set<std::string> out;
    for (const char** p = BUILTIN_SCAM_ADDRESSES; *p; ++p) out.insert(*p);
    std::ifstream f((GetDataDir() / "scam-addresses.txt").string());
    std::string line;
    while (std::getline(f, line)) {
        line.erase(0, line.find_first_not_of(" \t\r"));
        line.erase(line.find_last_not_of(" \t\r") + 1);
        if (!line.empty() && line[0] != '#') out.insert(line);
    }
    return out;
}

// same start and end as a known address, but not the same: the classic "address poisoning" trick
static bool LooksLike(const std::string& a, const std::string& b)
{
    if (a == b || a.size() < 10 || b.size() < 10) return false;
    return a.compare(1, 4, b, 1, 4) == 0 && a.compare(a.size() - 4, 4, b, b.size() - 4, 4) == 0;
}

SendRisk SendGuard::check(const QList<SendCoinsRecipient>& recipients, CAmount balance)
{
    SendRisk risk;
    if (!pwalletMain) return risk;

    // addresses this wallet knows: contacts + every address it has paid before
    std::set<std::string> known;
    {
        LOCK2(cs_main, pwalletMain->cs_wallet);
        for (const auto& it : pwalletMain->mapAddressBook) known.insert(EncodeDestination(it.first));
        for (const auto& it : pwalletMain->mapWallet) {
            const CWalletTx& wtx = it.second;
            if (!pwalletMain->IsFromMe(wtx)) continue;
            for (const CTxOut& out : wtx.vout) {
                CTxDestination dest;
                if (!pwalletMain->IsMine(out) && ExtractDestination(out.scriptPubKey, dest)) known.insert(EncodeDestination(dest));
            }
        }
    }
    const std::set<std::string> scam = LoadScamList();

    CAmount total = 0;
    for (const SendCoinsRecipient& r : recipients) {
        const std::string addr = r.address.toStdString();
        total += r.amount;
        {
            LOCK(pwalletMain->cs_wallet);
            if (IsMine(*pwalletMain, DecodeDestination(addr)) != ISMINE_NO) continue; // own address
        }
        if (scam.count(addr)) {
            risk.score += 100;
            risk.reasons << QObject::tr("%1 is on the scam address list.").arg(r.address);
            continue;
        }
        bool lookalike = false;
        for (const std::string& k : known) {
            if (LooksLike(addr, k)) {
                risk.score += 60;
                risk.reasons << QObject::tr("%1 looks like %2, an address you used before, but it is different. "
                                            "Scammers create look-alike addresses. Check every character.")
                                    .arg(r.address, QString::fromStdString(k));
                lookalike = true;
                break;
            }
        }
        if (!lookalike && !known.count(addr)) {
            risk.score += 25;
            risk.reasons << QObject::tr("You have never sent to %1 before and it is not in your contacts.").arg(r.address);
        }
    }
    if (balance > 0 && total * 10 > balance * 9) {
        risk.score += 35;
        risk.reasons << QObject::tr("You are sending more than 90% of your balance.");
    } else if (balance > 0 && total * 2 > balance) {
        risk.score += 20;
        risk.reasons << QObject::tr("You are sending more than half of your balance.");
    }
    return risk;
}

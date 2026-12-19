// Copyright (c) 2026 The Blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BLOCKIDCOIN_SENDGUARD_H
#define BLOCKIDCOIN_SENDGUARD_H

#include "amount.h"
#include <QList>
#include <QStringList>

class SendCoinsRecipient;

/**
 * Smart scam warning: scores a payment before it is sent.
 *  - address on the scam list (built-in + <datadir>/scam-addresses.txt)      +100
 *  - looks like an address you used before but is different (poisoning)     +60
 *  - never sent to before and not in contacts                                +25
 *  - more than 50% / 90% of the balance                                      +20 / +35
 * 30+ = medium, 60+ = high: the wallet asks before showing the confirm screen.
 */
struct SendRisk {
    int score = 0;
    QStringList reasons;
    bool warn() const { return score >= 30; }
    QString level() const;
};

namespace SendGuard {
SendRisk check(const QList<SendCoinsRecipient>& recipients, CAmount balance);
}

#endif // BLOCKIDCOIN_SENDGUARD_H

// Copyright (c) 2010 Satoshi Nakamoto
// Copyright (c) 2009-2015 The Bitcoin developers
// Copyright (c) 2014-2015 The Dash developers
//Copyright (c) 2015-2020 The PIVX developers
//Copyright (c) 2020 The blockidcoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "chainparams.h"

#include "chainparamsseeds.h"
#include "consensus/merkle.h"
#include "util.h"
#include "utilstrencodings.h"

#include <boost/assign/list_of.hpp>

#include <assert.h>

// BID 3.0 mainnet genesis (fresh chain)
#define BID3_GENESIS_TIME 1766000000
#define BID3_GENESIS_NONCE 681132

static CBlock CreateGenesisBlock(const char* pszTimestamp, const CScript& genesisOutputScript, uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    CMutableTransaction txNew;
    txNew.nVersion = 1;
    txNew.vin.resize(1);
    txNew.vout.resize(1);
    txNew.vin[0].scriptSig = CScript() << 486604799 << CScriptNum(4) << std::vector<unsigned char>((const unsigned char*)pszTimestamp, (const unsigned char*)pszTimestamp + strlen(pszTimestamp));
    txNew.vout[0].nValue = genesisReward;
    txNew.vout[0].scriptPubKey = genesisOutputScript;

    CBlock genesis;
    genesis.vtx.push_back(txNew);
    genesis.hashPrevBlock.SetNull();
    genesis.nVersion = nVersion;
    genesis.nTime    = nTime;
    genesis.nBits    = nBits;
    genesis.nNonce   = nNonce;
    genesis.hashMerkleRoot = BlockMerkleRoot(genesis);
    return genesis;
}

static CBlock CreateGenesisBlock(uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    const char* pszTimestamp = "BLOCKIDCOIN 3.0 fresh chain - December 2026";
    const CScript genesisOutputScript = CScript() << ParseHex("04678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5f") << OP_CHECKSIG;
    return CreateGenesisBlock(pszTimestamp, genesisOutputScript, nTime, nNonce, nBits, nVersion, genesisReward);
}

/**
 * Main network
 */
/**
 * What makes a good checkpoint block?
 * + Is surrounded by blocks with reasonable timestamps
 *   (no blocks before with a timestamp after, none after with
 *    timestamp before)
 * + Contains no strange transactions
 */
// BID 3.0 fresh chain: genesis only until the network has history
static Checkpoints::MapCheckpoints mapCheckpoints =
    boost::assign::map_list_of(0, uint256S("0x00000d5f39783563b264c6a24aafcf9a13004120e35d1324fc04414c77d35030"));

static const Checkpoints::CCheckpointData data = {
    &mapCheckpoints,
    BID3_GENESIS_TIME, // * UNIX timestamp of last checkpoint block
    0,          // * total number of transactions between genesis and last checkpoint
                //   (the tx=... number in the SetBestChain debug.log lines)
    2000        // * estimated number of transactions per day after checkpoint
};

static Checkpoints::MapCheckpoints mapCheckpointsTestnet =
    boost::assign::map_list_of(0, uint256S("0x001"))
 ;
static const Checkpoints::CCheckpointData dataTestnet = {
    &mapCheckpointsTestnet,
    1610066000,
    0,
    250};

static Checkpoints::MapCheckpoints mapCheckpointsRegtest =
    boost::assign::map_list_of(0, uint256S("0x001"));
static const Checkpoints::CCheckpointData dataRegtest = {
    &mapCheckpointsRegtest,
    1610068000,
    0,
    100};


/**
 * BID 3.0 premine: one address per allocation, each released in equal yearly parts.
 * Part 1 is unlocked at launch, part k unlocks at block 1 + (k-1) * nPeriodBlocks.
 * Every part is a separate output of block 1; consensus rejects spending it before its unlock block.
 */
struct VestingAllocation {
    const char* label;
    const char* address;
    CAmount nTotal;
};

static std::vector<Consensus::VestingOutput> BuildVesting(const std::vector<VestingAllocation>& allocations, int nParts, int nPeriodBlocks)
{
    std::vector<Consensus::VestingOutput> out;
    for (const VestingAllocation& a : allocations) {
        const CAmount part = a.nTotal / nParts;
        for (int k = 0; k < nParts; k++) {
            const CAmount amount = (k == nParts - 1) ? a.nTotal - part * (nParts - 1) : part; // the last part takes any remainder
            out.push_back({a.address, amount, k == 0 ? 0 : 1 + k * nPeriodBlocks,
                           strprintf("%s %d/%d", a.label, k + 1, nParts)});
        }
    }
    return out;
}

static const int BID_VESTING_PARTS = 10;              // 10% at launch, then 10% a year
static const int BID_VESTING_YEAR_BLOCKS = 525600;    // 365 days of 60-second blocks

class CMainParams : public CChainParams
{
public:
    CMainParams()
    {
        networkID = CBaseChainParams::MAIN;
        strNetworkID = "main";

        genesis = CreateGenesisBlock(BID3_GENESIS_TIME, BID3_GENESIS_NONCE, 0x1e0ffff0, 1, 0);
        consensus.hashGenesisBlock = genesis.GetHash();
        assert(consensus.hashGenesisBlock == uint256S("0x00000d5f39783563b264c6a24aafcf9a13004120e35d1324fc04414c77d35030"));
        assert(genesis.hashMerkleRoot == uint256S("0x3415073f0586eda1f43af91086e3cc661bf63c31d6174b6a6c9e2bfc1967406c"));

        consensus.fPowAllowMinDifficultyBlocks = false;
        consensus.powLimit   = ~UINT256_ZERO >> 20;   // blockidcoin starting difficulty is 1 / 2^12
        consensus.posLimitV1 = ~UINT256_ZERO >> 24;
        consensus.posLimitV2 = ~UINT256_ZERO >> 20;
        consensus.nBudgetCycleBlocks = 43200;       // approx. 1 every 30 days
        consensus.nBudgetFeeConfirmations = 6;      // Number of confirmations for the finalization fee
        consensus.nCoinbaseMaturity = 90;
        consensus.nFutureTimeDriftPoW = 7200;
        consensus.nFutureTimeDriftPoS = 180;
        consensus.nMasternodeCountDrift = 20;       // num of MN we allow the see-saw payments to be off by
        consensus.nMaxMoneyOut = 500000000 * COIN;     // BID 3.0 lifetime issuance cap
        consensus.nPoolMaxTransactions = 3;
        consensus.nProposalEstablishmentTime = 60 * 60 * 24;    // must be at least a day old to make it into a budget
        consensus.nStakeMinAge = 2 * 60 * 60;          // 2 hours
        consensus.nMinStakeAmount = 1000 * COIN;       // per stake input
        // Premine 5,000,000 BID (block 1): 6 allocation addresses, 10% unlocked at launch, then 10% every year.
        // Addresses from the client (2026-12-19), generated in the BID 3.0 wallet.
        consensus.vVesting = BuildVesting({
            {"Core team",             "GKKxW3RgfNNi3c55kkbZQUoyPfiZoXZBK1", 2000000 * COIN},   // 40%
            {"Advisors",              "GcHwzu7QjeB57cSAQH3ccUbBEpraHFaR4o",  100000 * COIN},   //  2%
            {"Marketing & Publicity", "GffWLyj6CDQ7FarjBKz3RTzh1ugCNeQ8ta",  650000 * COIN},   // 13%
            {"Blockchain Support",    "GctrE7GDVBcM3mMvHgWcp9LuBxU4eTsqNi", 1500000 * COIN},   // 30%
            {"Community growth",      "GeeuNtcEfzMXScY2LtDMUH8iF1kyKCtfkm",  500000 * COIN},   // 10%
            {"Partnerships",          "GaGs5eokRyt5wcg3HaMsBiYiYubAn7uxwR",  250000 * COIN},   //  5%
        }, BID_VESTING_PARTS, BID_VESTING_YEAR_BLOCKS);
        // Fees of every PoS block: 60% masternode, 20% staker, 20% team (client, 2026-12-19, from launch)
        consensus.strTeamFeeAddress = "GePTNHFcHVDiPpYtfTQTrekCFsAdGJ5x3M";
        // PoW blocks 2-1000 (250 BID each) may only pay the client's 10 dev addresses, in turn: nobody else can mine them.
        // Client's 10 dev addresses (2026-12-26). Block h pays address (h - 2) % 10.
        consensus.vPoWAddresses = {
            "GQM8z7HnTjN2wLHpAj5ZFhVGUgwNHxc6ZD", "GZjaTeUZKNgSiZherMtewFWF68W3QSRAN8", "GYCpK4qaBrur5a8d62CtNGonNj3uXusw6t",
            "GPMTn8W3hzDBpsW1tienNygBn2pcVHkgbW", "GTtj2U1fpczEufdSPBUKen15Wbmvr5t7Le", "GWrd549xUSdQKVugtsuGLF2CaQ7juyxWEg",
            "GQhk8MQ8omy9J9dryXwBWydYoUAM6bwF1V", "Gduu8DjGaYaMZDEG8cnA3DkDeKMR6zvyNP", "GL8KLNgBFqPrRjdzhVvx5NbTrq4nkCgC3k",
            "GV7DUY3nmUyZ7gXUUPhJ56YrRij4iqy6mb"};
        consensus.nStakeMinDepth = 100;
        consensus.nTargetTimespan = 40 * 60;
        consensus.nTargetTimespanV2 = 30 * 60;
        consensus.nTargetSpacing = 1 * 60;
        consensus.nTimeSlotLength = 15;
        // timelock after last collateral change
        // 1-year collateral lock (kept, client 2026-12-18): an output of the masternode collateral amount can't be
        // spent normally for 525,600 blocks (365 days). After a phase change the old amount is no longer collateral
        // (50-block grace), so it unlocks and the owner can move to the new collateral.
        consensus.nCollateralMaturityEnforcementHeight = 0;
        consensus.nCollateralMaturity = 525600;
				
        // spork keys
        // BID 3.0: new spork key, old keys no longer accepted (private key kept off the repo)
        consensus.strSporkPubKey = "0444aa62db9ef7195a09a32215a31e129aec6a566ab03ad42be7ea54cea5cc23998f08931a1ec84de2300a5a55c6be4fd2e664965b60e7d195289c4e8e7d4ce3f1";
        consensus.strSporkPubKeyOld = "";
        consensus.nTime_EnforceNewSporkKey = 1610064000;
        consensus.nTime_RejectOldSporkKey = 1610060000;

        // height-based activations
        consensus.height_last_PoW = 1000;
        consensus.height_start_BIP65 = 1003;
        consensus.height_start_MessSignaturesV2 = 1030;  // height_start_TimeProtoV2
        consensus.height_start_StakeModifierNewSelection = 1;
        consensus.height_start_StakeModifierV2 = 1001;
        consensus.height_start_TimeProtoV2 = 1030;

        // Network upgrades
        consensus.vUpgrades[Consensus::BASE_NETWORK].nActivationHeight =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_TESTDUMMY].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;
        consensus.vUpgrades[Consensus::UPGRADE_PURPLE_FENIX].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;

        /**
         * The message start string is designed to be unlikely to occur in normal data.
         * The characters are rarely used upper ASCII, not valid as UTF-8, and produce
         * a large 4-byte int at any alignment.
         */
        pchMessageStart[0] = 0xb1;   // BID 3.0: new magic, old-chain nodes cannot connect
        pchMessageStart[1] = 0xd3;
        pchMessageStart[2] = 0x7c;
        pchMessageStart[3] = 0xe5;
        nDefaultPort = 8351;

        // BID 3.0 seed nodes (BSEED-01..03), also in chainparamsseeds.h as fixed seeds
        vSeeds.push_back(CDNSSeedData("bseed-01", "155.138.149.22"));
        vSeeds.push_back(CDNSSeedData("bseed-02", "199.247.1.227"));
        vSeeds.push_back(CDNSSeedData("bseed-03", "104.156.233.29"));

        // Note that of those with the service bits flag, most only support a subset of possible options

        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1, 38); // BID addresses start with 'R'
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1, 8); // BID script addresses start with '4'
        base58Prefixes[STAKING_ADDRESS] = std::vector<unsigned char>(1, 63); // BID private keys start with 'S'
        base58Prefixes[SECRET_KEY] = std::vector<unsigned char>(1, 212);
        // BID BIP32 pubkeys start with 'xpub' (Bitcoin defaults)
    	base58Prefixes[EXT_PUBLIC_KEY] = boost::assign::list_of(0x04)(0x88)(0xB2)(0x1E).convert_to_container<std::vector<unsigned char> >();
    	// BID BIP32 prvkeys start with 'xprv' (Bitcoin defaults)
    	base58Prefixes[EXT_SECRET_KEY] = boost::assign::list_of(0x04)(0x88)(0xAD)(0xE4).convert_to_container<std::vector<unsigned char> >();
    	// BIP44 coin type is from https://github.com/satoshilabs/slips/blob/master/slip-0044.md
    	base58Prefixes[EXT_COIN_TYPE] = boost::assign::list_of(0x80)(0x00)(0x00)(0x77).convert_to_container<std::vector<unsigned char> >();

        vFixedSeeds = std::vector<SeedSpec6>(pnSeed6_main, pnSeed6_main + ARRAYLEN(pnSeed6_main));
    }

    const Checkpoints::CCheckpointData& Checkpoints() const
    {
        return data;
    }

};
static CMainParams mainParams;

/**
 * Testnet (v3)
 */
class CTestNetParams : public CMainParams
{
public:
    CTestNetParams()
    {
        networkID = CBaseChainParams::TESTNET;
        strNetworkID = "test";
/*
//! Modify the TESTNET genesis block so the timestamp is valid for a later start.
*/
        genesis = CreateGenesisBlock(1610066000, 0, 0x1e0ffff0, 1, 250 * COIN);        
        consensus.hashGenesisBlock = genesis.GetHash();
	//assert(consensus.hashGenesisBlock == uint256S("0x001"));
        //assert(genesis.hashMerkleRoot == uint256S("0x001"));

        consensus.fPowAllowMinDifficultyBlocks = true;
        consensus.powLimit   = ~UINT256_ZERO >> 14;   // blockidcoin starting difficulty is 1 / 2^12
        consensus.posLimitV1 = ~UINT256_ZERO >> 24;
        consensus.posLimitV2 = ~UINT256_ZERO >> 20;
        consensus.nBudgetCycleBlocks = 43200;       // approx. 1 every 30 days
        consensus.nBudgetFeeConfirmations = 6;      // Number of confirmations for the finalization fee
        consensus.nCoinbaseMaturity = 60;
        consensus.nFutureTimeDriftPoW = 7200;
        consensus.nFutureTimeDriftPoS = 180;
        consensus.nMasternodeCountDrift = 20;       // num of MN we allow the see-saw payments to be off by
        consensus.nMaxMoneyOut = 500000000 * COIN;
        consensus.nPoolMaxTransactions = 3;
        consensus.nProposalEstablishmentTime = 60 * 60 * 24;    // must be at least a day old to make it into a budget
        consensus.nStakeMinAge = 2 * 60 * 60;
        consensus.nMinStakeAmount = 1000 * COIN;
        // Testnet premine: same 6 allocations as mainnet with test keys (~/Sites/bid-build/testnet-vesting-keys.txt),
        // but a "year" is 1,440 blocks (one day) so the yearly releases can be tested.
        consensus.vVesting = BuildVesting({
            {"Core team",             "XQM7ju6vMPyuVkK9bg4XEGQyzoE4YS7wgX", 2000000 * COIN},
            {"Advisors",              "XBPozgV8P4pT6DyE4TtSjqYUXWqj6cVRKe",  100000 * COIN},
            {"Marketing & Publicity", "XZEcYCVus1Akqpyin6HLgRhmhpPnUjk3HG",  650000 * COIN},
            {"Blockchain Support",    "XNbjv5gkjjDtH1xQ1gucykbpUXWmYCDuxo", 1500000 * COIN},
            {"Community growth",      "XUvmTJvnJkH8WjEYMSrArEYycKHvcQPNFU",  500000 * COIN},
            {"Partnerships",          "XPC2nAy6YRDdyagDiDSRGgnGDHSCJCi1PL",  250000 * COIN},
        }, BID_VESTING_PARTS, 1440);
        consensus.strTeamFeeAddress = "XQM7ju6vMPyuVkK9bg4XEGQyzoE4YS7wgX"; // testnet: the core-team test key
        consensus.vPoWAddresses = {   // testnet: the 6 allocation test keys
            "XQM7ju6vMPyuVkK9bg4XEGQyzoE4YS7wgX", "XBPozgV8P4pT6DyE4TtSjqYUXWqj6cVRKe", "XZEcYCVus1Akqpyin6HLgRhmhpPnUjk3HG",
            "XNbjv5gkjjDtH1xQ1gucykbpUXWmYCDuxo", "XUvmTJvnJkH8WjEYMSrArEYycKHvcQPNFU", "XPC2nAy6YRDdyagDiDSRGgnGDHSCJCi1PL"};
        consensus.nStakeMinDepth = 100;
        consensus.nTargetTimespan = 40 * 60;
        consensus.nTargetTimespanV2 = 30 * 60;
        consensus.nTargetSpacing = 1 * 60;
        consensus.nTimeSlotLength = 15;
        // timelock after last collateral change
        consensus.nCollateralMaturityEnforcementHeight = 0;
        consensus.nCollateralMaturity = 1440; // testnet: 1 day stands for 1 year (like the vesting releases)

        // spork keys
        consensus.strSporkPubKey = "04f002e7dda3ce17af05d3d3e8a3439360e6322d2384a7bdc6cd218cb7c3255b49c3ec3970c2a421831013edb937b48559769c3dcd239a9dabb1fc91041a9c3ddc";
        consensus.strSporkPubKeyOld = "";
        consensus.nTime_EnforceNewSporkKey = 1610066000;
        consensus.nTime_RejectOldSporkKey = 1610060000;

        // height based activations: same as mainnet so the testnet runs the launch path
        consensus.height_last_PoW = 1000;
        consensus.height_start_BIP65 = 1003;
        consensus.height_start_MessSignaturesV2 = 1030;
        consensus.height_start_StakeModifierNewSelection = 1;
        consensus.height_start_StakeModifierV2 = 1001;
        consensus.height_start_TimeProtoV2 = 1030;

        // Network upgrades
        consensus.vUpgrades[Consensus::BASE_NETWORK].nActivationHeight =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_TESTDUMMY].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;
        consensus.vUpgrades[Consensus::UPGRADE_PURPLE_FENIX].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;

        /**
         * The message start string is designed to be unlikely to occur in normal data.
         * The characters are rarely used upper ASCII, not valid as UTF-8, and produce
         * a large 4-byte int at any alignment.
         */
        
        pchMessageStart[0] = 0xb2;   // BID 3.0 testnet: new magic, old testnet nodes cannot connect
        pchMessageStart[1] = 0xd4;
        pchMessageStart[2] = 0x7d;
        pchMessageStart[3] = 0xe6;
        nDefaultPort = 18351;

        vFixedSeeds.clear();
        vSeeds.clear();
        
        // nodes with support for servicebits filtering should be at the top

        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1, 75); // BID addresses start with 'X'
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1, 4); // BID script addresses start with '3'
        base58Prefixes[STAKING_ADDRESS] = std::vector<unsigned char>(1, 80); // BID private keys start with 'Z'
        base58Prefixes[SECRET_KEY] = std::vector<unsigned char>(1, 212);
        // BID BIP32 pubkeys start with 'xpub' (Bitcoin defaults)
	base58Prefixes[EXT_PUBLIC_KEY] = boost::assign::list_of(0x04)(0x88)(0xB2)(0x1E).convert_to_container<std::vector<unsigned char> >();
	// BID BIP32 prvkeys start with 'xprv' (Bitcoin defaults)
	base58Prefixes[EXT_SECRET_KEY] = boost::assign::list_of(0x04)(0x88)(0xAD)(0xE4).convert_to_container<std::vector<unsigned char> >();
	// BIP44 coin type is from https://github.com/satoshilabs/slips/blob/master/slip-0044.md
	base58Prefixes[EXT_COIN_TYPE] = boost::assign::list_of(0x80)(0x00)(0x00)(0x77).convert_to_container<std::vector<unsigned char> >();

        vFixedSeeds = std::vector<SeedSpec6>(pnSeed6_test, pnSeed6_test + ARRAYLEN(pnSeed6_test));
    }

    const Checkpoints::CCheckpointData& Checkpoints() const
    {
        return dataTestnet;
    }
};
static CTestNetParams testNetParams;

/**
 * Regression test
 */
class CRegTestParams : public CTestNetParams
{
public:
    CRegTestParams()
    {
        networkID = CBaseChainParams::REGTEST;
        strNetworkID = "regtest";
/*
//! Modify the REGTEST genesis block so the timestamp is valid for a later start.
*/
        genesis = CreateGenesisBlock(1610068000, 0, 0x1e0ffff0, 1, 250 * COIN);        
        consensus.hashGenesisBlock = genesis.GetHash();
	//assert(consensus.hashGenesisBlock == uint256S("0x001"));
        //assert(genesis.hashMerkleRoot == uint256S("0x001"));

        consensus.fPowAllowMinDifficultyBlocks = true;
        consensus.powLimit   = ~UINT256_ZERO >> 14;   // blockidcoin starting difficulty is 1 / 2^12
        consensus.posLimitV1 = ~UINT256_ZERO >> 24;
        consensus.posLimitV2 = ~UINT256_ZERO >> 20;
        consensus.nBudgetCycleBlocks = 43200;       // approx. 1 every 30 days
        consensus.nBudgetFeeConfirmations = 6;      // Number of confirmations for the finalization fee
        consensus.nCoinbaseMaturity = 30;
        consensus.nFutureTimeDriftPoW = 7200;
        consensus.nFutureTimeDriftPoS = 180;
        consensus.nMasternodeCountDrift = 20;       // num of MN we allow the see-saw payments to be off by
        consensus.nMaxMoneyOut = 500000000 * COIN;
        consensus.nPoolMaxTransactions = 3;
        consensus.nProposalEstablishmentTime = 60 * 60 * 24;    // must be at least a day old to make it into a budget
        consensus.nStakeMinAge = 60 * 60;
        consensus.nMinStakeAmount = 1000 * COIN;
        // test premine: 2M unlocked, 2M locked to height 400, 1M locked to height 600
        consensus.vVesting = {
            {"XNtNmcA7Z8FTw5mmZvTzyobZjKMBmvgNT5", 2000000 * COIN, 0},
            {"XPoAMeRkH5fczcWXGu4aG7wt6qWrRVrB24", 2000000 * COIN, 400},
            {"XJugdx1HHVgbGrUFSJDBqkjvDpSmVFGn84", 1000000 * COIN, 600},
        };
        consensus.strTeamFeeAddress = "XZK13WATaxPHTmSRXJR2fQBgc9tu7PMvGr"; // regtest: no key, only receives
        consensus.vPoWAddresses = {"XNtNmcA7Z8FTw5mmZvTzyobZjKMBmvgNT5", "XPoAMeRkH5fczcWXGu4aG7wt6qWrRVrB24"}; // regtest test keys
        consensus.nStakeMinDepth = 100;
        consensus.nTargetTimespan = 40 * 60;
        consensus.nTargetTimespanV2 = 30 * 60;
        consensus.nTargetSpacing = 1 * 60;
        consensus.nTimeSlotLength = 15;
        // timelock after last collateral change
        consensus.nCollateralMaturityEnforcementHeight = 650000;
        consensus.nCollateralMaturity = 262800; // 1 year

        /* Spork Key for RegTest:
        WIF private key: 932HEevBSujW2ud7RfB1YF91AFygbBRQj3de3LyaCRqNzKKgWXi
        private key hex: bd4960dcbd9e7f2223f24e7164ecb6f1fe96fc3a416f5d3a830ba5720c84b8ca
        Address: yCvUVd72w7xpimf981m114FSFbmAmne7j9
        */
        consensus.strSporkPubKey = "0443001cf6251a78a0cd65dcdf6730d4839701e3f276284597e5d8b881cd6e7f7f83e21bcec6262ace88d54e1b7319160ff3e6ee319fbd5a3860f1cc9a5440e483"; // BID 3.0: regtest-only test key
        consensus.strSporkPubKeyOld = "";
        consensus.nTime_EnforceNewSporkKey = 1610068000;
        consensus.nTime_RejectOldSporkKey = 1610060000;

        // height based activations
        consensus.height_last_PoW = 250;   // stake modifier V2 starts right after (251), as on mainnet (1000/1001)
        consensus.height_start_BIP65 = 851019;              // Not defined for regtest. Inherit TestNet value.
        consensus.height_start_MessSignaturesV2 = 1;
        consensus.height_start_StakeModifierNewSelection = 0;
        consensus.height_start_StakeModifierV2 = 251;       // start with modifier V2 on regtest
        consensus.height_start_TimeProtoV2 = 999999999;

        // Network upgrades
        consensus.vUpgrades[Consensus::BASE_NETWORK].nActivationHeight =
                Consensus::NetworkUpgrade::ALWAYS_ACTIVE;
        consensus.vUpgrades[Consensus::UPGRADE_TESTDUMMY].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;
        consensus.vUpgrades[Consensus::UPGRADE_PURPLE_FENIX].nActivationHeight =
                Consensus::NetworkUpgrade::NO_ACTIVATION_HEIGHT;

        /**
         * The message start string is designed to be unlikely to occur in normal data.
         * The characters are rarely used upper ASCII, not valid as UTF-8, and produce
         * a large 4-byte int at any alignment.
         */

        pchMessageStart[0] = 0xaa;
        pchMessageStart[1] = 0xcb;
        pchMessageStart[2] = 0x7c;
        pchMessageStart[3] = 0xad;
        nDefaultPort = 8552;

        vFixedSeeds.clear(); //! Testnet mode doesn't have any fixed seeds.
        vSeeds.clear();      //! Testnet mode doesn't have any DNS seeds.
    }

    const Checkpoints::CCheckpointData& Checkpoints() const
    {
        return dataRegtest;
    }

    void UpdateNetworkUpgradeParameters(Consensus::UpgradeIndex idx, int nActivationHeight)
    {
        assert(idx > Consensus::BASE_NETWORK && idx < Consensus::MAX_NETWORK_UPGRADES);
        consensus.vUpgrades[idx].nActivationHeight = nActivationHeight;
    }
};
static CRegTestParams regTestParams;

static CChainParams* pCurrentParams = 0;

const CChainParams& Params()
{
    assert(pCurrentParams);
    return *pCurrentParams;
}

CChainParams& Params(CBaseChainParams::Network network)
{
    switch (network) {
    case CBaseChainParams::MAIN:
        return mainParams;
    case CBaseChainParams::TESTNET:
        return testNetParams;
    case CBaseChainParams::REGTEST:
        return regTestParams;
    default:
        assert(false && "Unimplemented network");
        return mainParams;
    }
}

void SelectParams(CBaseChainParams::Network network)
{
    SelectBaseParams(network);
    pCurrentParams = &Params(network);
}

bool SelectParamsFromCommandLine()
{
    CBaseChainParams::Network network = NetworkIdFromCommandLine();
    if (network == CBaseChainParams::MAX_NETWORK_TYPES)
        return false;

    SelectParams(network);
    return true;
}

void UpdateNetworkUpgradeParameters(Consensus::UpgradeIndex idx, int nActivationHeight)
{
    regTestParams.UpdateNetworkUpgradeParameters(idx, nActivationHeight);
}

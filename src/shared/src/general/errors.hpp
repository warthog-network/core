#pragma once

#include "general/errors_forward.hpp"
#include <cstdint>
////////////////////////////////////
// LIST OF ERROR CODES            //
////////////////////////////////////
// These codes are used to describe why a connection was
// closed by a peer or by our end.

// LIBUV ERROR CODES
// -----------------
// Libuv error codes  are negative and are returned
// by libuv routines are mainly network related such as
// host unreachable, address already in use, broken pipe
// etc.

// ADDITIONAL ERROR CODES
// -------------------
// Misbehaviour, range [1-999]:
// Other codes, range [1000-1999]
#define ADDITIONAL_ERRNO_MAP(XX)                                                            \
    /*001 - 200: Errors*/                                                                   \
    XX(0, ENOERROR, "No error")                                                             \
    XX(1, EMSGTYPE, "Unknown or invalid message type")                                      \
    XX(2, EMSGLEN, "Message length outside allowed range")                                  \
    XX(4, ECHECKSUM, "Message checksum mismatch")                                           \
    XX(5, EMSGFLOOD, "Message rate limit exceeded")                                         \
    XX(6, ENOBATCH, "Peer did not provide batch")                                           \
    XX(7, EBUFFERFULL, "Send buffer full")                                                  \
    XX(8, EBATCHSIZE, "Invalid batch size")                                                 \
    XX(9, EHEADERLINK, "Block header previous hash mismatch")                               \
    XX(10, EPOW, "Invalid proof of work")                                                   \
    XX(11, ETIMESTAMP, "Block timestamp violates consensus rule")                           \
    XX(12, EDIFFICULTY, "Block target does not match expected difficulty")                  \
    XX(13, EHANDSHAKE, "Invalid handshake")                                                 \
    XX(14, EVERSION, "Unsupported protocol version")                                        \
    XX(15, EREORGWORK, "Peer reorganized to a shorter chain")                               \
    XX(16, EDESCRIPTOR, "Non-consecutive descriptor")                                       \
    XX(17, EMROOT, "Merkle root mismatch")                                                  \
    XX(18, ENOBLOCK, "Peer did not provide block")                                          \
    XX(19, EUNREQUESTED, "Unexpected or unrequested message")                               \
    XX(20, EIDNOTREFERENCED, "New account is not referenced by any credit")                 \
    XX(21, EADDRPOLICY, "New address already exists or is duplicated")                      \
    XX(22, EBALANCE, "Insufficient balance")                                                \
    XX(23, ECORRUPTEDSIG, "Corrupted signature")                                            \
    XX(24, ETIMEOUT, "Connection timed out")                                                \
    XX(25, ESWITCHING, "Node is busy switching chains")                                     \
    XX(26, ENONCE, "Duplicate transaction nonce")                                           \
    XX(27, EDUST, "Transaction fee too low")                                                \
    XX(28, EBLOCKSIZE, "Block exceeds maximum size")                                        \
    XX(29, EPINHEIGHT, "Transaction pin height out of range")                               \
    XX(30, ECLOCKTOLERANCE, "Block timestamp too far in the future")                        \
    XX(31, EINVDSC, "Invalid chain descriptor state")                                       \
    XX(32, EAPPEND, "Invalid chain append")                                                 \
    XX(33, EFORK, "Invalid chain fork")                                                     \
    XX(56, ENOTFOUND, "Not found")                                                          \
    XX(57, EEMPTY, "Peer returned empty response for unexpired request")                    \
    XX(58, EFAKEHEIGHT, "Fake height advertised by node")                                   \
    XX(59, EFAKEWORK, "Fake total work advertised by node")                                 \
    XX(60, EBADMATCH, "Unexpected header chain match")                                      \
    XX(61, EBADMISMATCH, "Unexpected header chain mismatch")                                \
    XX(62, EBADPROBE, "Inconsistent probe message")                                         \
    XX(63, EPROBEDESCRIPTOR, "Current probe descriptor does not match")                     \
    XX(64, ERESTRICTED, "Peer exceeded requested response limits")                          \
    XX(65, ENOPINHEIGHT, "Height is not a pin height")                                      \
    XX(66, EBADLEADER, "Unknown leader public key")                                         \
    XX(67, ELEADERMISMATCH, "Leader snapshot does not match chain")                         \
    XX(68, ELOWPRIORITY, "Leader snapshot priority not higher than current")                \
    XX(69, EBADPUBKEY, "Invalid public key")                                                \
    XX(70, EBADPRIVKEY, "Invalid private key")                                              \
    XX(71, EBADADDRESS, "Invalid address or checksum")                                      \
    XX(72, EBADHEIGHT, "Invalid height")                                                    \
    XX(73, EZEROHEIGHT, "Height must not be zero")                                          \
    XX(74, EBADROLLBACK, "Rollback forbidden")                                              \
    XX(75, EBADROLLBACKLEN, "Rollback length must be shorter than chain")                   \
    XX(76, EMINEDDEPRECATED, "Mined block is stale or already applied")                     \
    XX(77, EBLOCKRANGE, "Block range is empty or exceeds maximum")                          \
    XX(78, EFORKHEIGHT, "Invalid fork height")                                              \
    XX(79, EPROBEHEIGHT, "Probe height must be nonzero")                                    \
    XX(80, EBATCHHEIGHT, "Batch height must be nonzero")                                    \
    XX(82, ESELFSEND, "Transaction cannot send to self")                                    \
    XX(83, EBLOCKVERSION, "Unsupported block version for height")                           \
    XX(84, EZEROAMOUNT, "Amount must not be zero")                                          \
    XX(85, ENOINIT, "First message must be an init or grid request")                        \
    XX(86, EINVINIT, "Only first message can be init message")                              \
    XX(87, EFAKEACCID, "Account id does not match transaction signer")                      \
    XX(88, EINV_FUNDS, "Invalid funds format")                                              \
    XX(89, EINV_BODY, "Invalid or oversized block body")                                    \
    XX(90, EINV_PAGE, "Page number must be nonzero")                                        \
    XX(91, EINV_PROBE, "Invalid probe response flags")                                      \
    XX(92, EINV_GRID, "Malformed grid header data")                                         \
    XX(93, EINV_TXREQ, "Too many transaction ids in request")                               \
    XX(94, EINV_ARGS, "Invalid or missing API argument")                                    \
    XX(95, EINV_TXREP, "Too many transactions in reply")                                    \
    XX(97, EINV_HEADERVEC, "Malformed or oversized header vector")                          \
    XX(98, EINV_BLOCKREPSIZE, "Block reply count does not match requested range")           \
    XX(99, EINV_RTCOFFER, "Invalid RTC forward offer key")                                  \
    XX(100, EDUP_RTCOFFER, "RTC forward offer key already used")                            \
    XX(101, ERTCINV_RFA, "Invalid RTC forward answer key")                                  \
    XX(102, ERTCDUP_RFA, "RTC forward answer key already used")                             \
    XX(103, ERTCINV_FA, "Invalid RTC forwarded answer key")                                 \
    XX(104, ERTCDUP_FA, "RTC forwarded answer key already used")                            \
    XX(105, ERTCIP_FA, "WebRTC forwarded answer IP mismatch")                               \
    XX(106, ERTCDISCARD_FA, "Invalid RTC forward request discard count")                    \
    XX(107, ERTCQUOTA_FO, "WebRTC forwarded offer quota exceeded")                          \
    XX(109, ERTCDUP_ID, "Duplicate WebRTC identity")                                        \
    XX(110, ERTCFAILED, "WebRTC connection failed")                                         \
    XX(111, ERTCCHANNEL_ERROR, "WebRTC data channel error")                                 \
    XX(112, ERTCCLOSED, "WebRTC connection was closed")                                     \
    XX(113, ERTCTEXT, "WebRTC text messages are not supported")                             \
    XX(114, ERTCUNIQUEIP, "WebRTC SDP must contain exactly one IP")                         \
    XX(115, ERTCUNIQUEIP_RFA, "WebRTC forward answer SDP must contain exactly one IP")      \
    XX(116, ERTCWRONGIP_RFA, "WebRTC forward answer IP does not match forwarded offer")     \
    XX(117, ERTCWRONGIP_FO, "WebRTC forward offer IP is not an own announced IP")           \
    XX(118, ERTCUNIQUEIP_RFO, "WebRTC forward offer SDP must contain exactly one IP")       \
    XX(119, ERTCUNVERIFIEDIP, "WebRTC offer IP was not verified for peer")                  \
    XX(120, ERTCDUP_DATACHANNEL, "Duplicate WebRTC data channel")                           \
    XX(121, ERTCUNEXP_VA, "Unexpected WebRTC verification answer")                          \
    XX(122, EADDRNOTFOUND, "Address not found")                                             \
    XX(123, EACCIDNOTFOUND, "Account id not found")                                         \
    XX(124, ECONNRATELIMIT, "Connection rate limit exceeded")                               \
    XX(125, EINITV1, "Init V1 not allowed from this peer")                                  \
    XX(126, EINITV3, "Init V3 not allowed from this peer")                                  \
    XX(127, EFROZENACC, "Account is frozen and cannot send")                                \
    XX(128, EHEADERRANGE, "Header range is empty or exceeds maximum")                       \
    XX(129, EBADPRICE, "Invalid price")                                                     \
    XX(130, EBADFEE, "Invalid fee")                                                         \
    XX(131, ETOKIDNOTFOUND, "Token id not found")                                           \
    XX(132, ENOPOOL, "Liquidity pool not found")                                            \
    XX(133, ERTCDISABLED, "WebRTC disabled, cannot receive message")                        \
    XX(134, EIDPOLICY, "Account id outside allowed range")                                  \
    XX(176, EGRIDPREFIX, "Grid does not match expected header prefix")                      \
    XX(177, EGRIDCOUNT, "Grid header count does not match chain length")                    \
    XX(179, EINV_WART, "Invalid WART amount")                                               \
    XX(180, EINV_SUPPLY, "Invalid asset supply")                                            \
    XX(181, ETXTYPESTATE, "Transaction type not allowed in current block version")          \
    XX(182, EASSETNAME, "Asset name must be 1 to 5 alphanumeric characters")                \
    XX(183, EZEROBASEQUOTE, "Base and quote amounts cannot both be zero")                   \
    XX(184, ETOKBALANCE, "Insufficient token balance")                                      \
    XX(185, EASSETHASHNOTFOUND, "Asset hash not found")                                     \
    XX(186, EASSETIDNOTFOUND, "Asset id not found")                                         \
    XX(187, ECANCELSELF, "Transaction cannot cancel itself")                                \
    XX(188, ECANCELFUTURE, "Cannot cancel transaction with a future pin height")            \
    XX(189, ETXTYPE, "Unknown transaction type")                                            \
    XX(190, EEXCESSBYTES, "Unexpected trailing bytes after parsing")                        \
    XX(191, EWARTTOKID, "WART cannot be used as a non-WART token id")                       \
    XX(192, EBLOCKV4, "Feature requires block version 4")                                   \
    XX(193, EZEROWART, "WART amount must not be zero")                                      \
    XX(194, EPOOLREDEEM, "Tried to redeem more liquidity than availabe in pool")            \
    XX(195, EINVBUY, "Invalid boolean flag value")                                          \
    XX(196, ETOKENDECIMALS, "Token decimals must be between 0 and 18")                      \
    XX(197, EINVSIG, "Signature does not match account address")                            \
    XX(198, EINCOMPLETEBATCH, "Incomplete header batch in response")                        \
    XX(199, EBATCHSIZERANGE, "Header batch response size outside requested range")          \
    /*200 - 299: Errors not leading to ban*/                                                \
    XX(200, ERTCNOSIGNAL, "WebRTC signaling connection not found (offer)")                  \
    XX(201, ERTCNOSIGNAL2, "WebRTC signaling connection not found (answer)")                \
    XX(202, EMSGINTEGRITY0, "Message data truncated while skipping")                        \
    XX(203, EMSGINTEGRITY1, "Trailing bytes after message")                                 \
    XX(204, EMSGINTEGRITY2, "Message data truncated while reading")                         \
    XX(206, ESTARTWEBSOCK, "Failed to start WebSocket connection")                          \
    XX(207, EWEBSOCK, "WebSocket connection error")                                         \
    XX(208, ERTCOWNIP, "Own announced IP is not present in WebRTC SDP")                     \
    XX(209, ERTCFWDREJECT, "WebRTC forwarded offer rejected by peer")                       \
    XX(210, ERTCCHANNEL_CLOSED, "WebRTC data channel closed")                               \
    XX(211, ERTCNOPEER, "WebRTC verification peer not found")                               \
    XX(212, ERTCNOIP, "Cannot select own WebRTC IP")                                        \
    XX(213, ERTCIDIP, "WebRTC verification offer IP does not match peer identity")          \
    XX(214, ERTCFEELER, "Normal feeler connection shutdown")                                \
    XX(216, EAPICMD, "Connection closed by API command")                                    \
    XX(217, EMINFEE, "Transaction fee below threshold")                                     \
    /*300 - 399: API triggered errors*/                                                     \
    XX(300, EINV_HEX, "Cannot parse hexadecimal input")                                     \
    XX(301, EBADNONCE, "Invalid or missing nonce")                                          \
    XX(302, EINEXACTFEE, "Fee cannot be represented exactly in compact form")               \
    XX(303, EBADAMOUNT, "Invalid or missing amount")                                        \
    XX(304, EPARSESIG, "Invalid signature format")                                          \
    XX(305, ENOTSYNCED, "Node not synced yet")                                              \
    XX(306, EBADTOKEN, "Invalid token")                                                     \
    XX(307, EINV_TOKEN, "Token specification must be 'asset:<hash>' or 'liquidity:<hash>'") \
    XX(308, ETOKENNOTFOUND, "Token not found")                                              \
    XX(309, EPARSEHASH, "Invalid hash format")                                              \
    XX(310, EBADLIQUIDITYFLAG, "Liquidity flag must be a boolean")                          \
    XX(311, EBADBUYFLAG, "Buy flag must be a boolean")                                      \
    XX(312, EBADCANCELHEIGHT, "Invalid or missing cancel height")                           \
    XX(313, ECANCLHNOPINH, "Cancel height must be a multiple of 32")                        \
    XX(314, EBADCANCELNONCE, "Invalid or missing cancel nonce")                             \
    XX(315, EBADASSETUNITS, "Invalid asset supply units")                                   \
    XX(316, EBADASSETDECIMALS, "Invalid asset decimals")                                    \
    XX(317, EBADHEADER, "Invalid header format")                                            \
    XX(318, EHTTPREQUEST, "HTTP request failed")                                            \
    XX(319, EINVJSON, "Invalid JSON received")                                              \
    XX(320, EINVINTERVAL, "Unsupported candle interval")                                    \
    XX(321, EINVARGCOMB, "Invalid combination of range arguments")                          \
    XX(322, ERANGETOOBIG, "Requested result range exceeds maximum size")                    \
    XX(323, EINVRANGE, "Range end precedes range start")                                    \
    XX(324, EAPINOTENABLED, "API method is not enabled on this node")                       \
    XX(325, EHASHRATEINTERVAL, "Hashrate estimate requires at least 2 blocks")              \
    XX(1000, ESIGTERM, "Received SIGTERM")                                                  \
    XX(1001, ESIGHUP, "Received SIGHUP")                                                    \
    XX(1002, ESIGINT, "Received SIGINT")                                                    \
    XX(1003, EREFUSED, "Connection refused by policy or ban")                               \
    XX(1005, EDUPLICATECONNECTION, "Duplicate connection")                                  \
    XX(1006, EEVICTED, "Connection was evicted")                                            \
    XX(2000, EBUG, "Unexpected internal error")

#define ERR_DEFINE(code, name, _) constexpr int32_t name = code;
ADDITIONAL_ERRNO_MAP(ERR_DEFINE)
#undef ERR_DEFINE

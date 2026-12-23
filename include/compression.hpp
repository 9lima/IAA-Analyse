// // deflate.hpp - RFC 1951 (DEFLATE Compressed Data Format) in C++17, header-only.
// //
// //   std::vector<uint8_t> deflate::compress(const uint8_t* p, size_t n, int level = 6);
// //   std::vector<uint8_t> deflate::decompress(const uint8_t* p, size_t n, size_t* consumed = nullptr);
// //
// // Raw DEFLATE streams only (no zlib / gzip wrapper). Errors throw deflate::error.
// //
// // Decoder: stored, fixed-Huffman and dynamic-Huffman blocks, full validation of
// //          code-length sets, distances and stored-block LEN/NLEN.
// // Encoder: LZ77 (32 KiB window, hash chains, lazy matching) + per-block choice
// //          between stored / fixed Huffman / dynamic Huffman, whichever is smallest.
// #pragma once

// #include <algorithm>
// #include <cstddef>
// #include <cstdint>
// #include <cstring>
// #include <queue>
// #include <stdexcept>
// #include <utility>
// #include <vector>

// namespace deflate {

// struct error : std::runtime_error {
//     using std::runtime_error::runtime_error;
// };

// namespace detail {

// constexpr int MAX_BITS = 15;       // max Huffman code length (lit/len and dist)
// constexpr int MAX_CL_BITS = 7;     // max code length for the code-length alphabet
// constexpr int WINDOW = 32768;      // 32 KiB sliding window
// constexpr int MIN_MATCH = 3;
// constexpr int MAX_MATCH = 258;

// // RFC 1951 section 3.2.5: length codes 257..285 and distance codes 0..29
// constexpr uint16_t LBASE[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
//                                 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
// constexpr uint8_t LEXT[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
//                               2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
// constexpr uint16_t DBASE[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,
//                                 33,  49,  65,  97,  129, 193,  257,  385,  513,  769,
//                                 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
// constexpr uint8_t DEXT[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
//                               6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

// // Order in which code-length-alphabet lengths are stored (section 3.2.7)
// constexpr uint8_t CL_ORDER[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

// // ============================================================================
// //  Decoder
// // ============================================================================

// class BitReader {
// public:
//     BitReader(const uint8_t* p, size_t n) : p_(p), n_(n) {}

//     //It reads bits in least-significant-bit-first order.
//     int bit() { 
//         if (cnt_ == 0) {
//             if (pos_ >= n_) throw error("inflate: unexpected end of input");
//             buf_ = p_[pos_++];
//             cnt_ = 8;
//         }
//         int b = buf_ & 1;
//         buf_ >>= 1;
//         --cnt_;
//         return b;
//     }
//     // Data elements other than Huffman codes are packed LSB-first.
//     uint32_t bits(int need) {
//         uint32_t v = 0;
//         for (int i = 0; i < need; ++i) v |= static_cast<uint32_t>(bit()) << i;
//         return v;
//     }
//     void align() { buf_ = 0; cnt_ = 0; }  // discard remaining bits of current byte

//     uint8_t byte() {
//         if (pos_ >= n_) throw error("inflate: unexpected end of input");
//         return p_[pos_++];
//     }
//     const uint8_t* cur() const { return p_ + pos_; }
//     size_t avail() const { return n_ - pos_; }
//     void skip(size_t k) { pos_ += k; }
//     size_t pos() const { return pos_; }

// private:
//     const uint8_t* p_;
//     size_t n_, pos_ = 0;
//     uint32_t buf_ = 0;
//     int cnt_ = 0;
// };

// // Canonical Huffman decoding table (count of codes per length + sorted symbols).
// struct Huffman {
//     uint16_t count[MAX_BITS + 1];
//     uint16_t symbol[288];

//     // Returns 0 if complete, >0 if incomplete, <0 if over-subscribed.
//     int build(const uint8_t* length, int n) {
//         std::memset(count, 0, sizeof count);
//         for (int s = 0; s < n; ++s) ++count[length[s]];
//         if (count[0] == n) return 0;
//         int left = 1;
//         for (int len = 1; len <= MAX_BITS; ++len) {
//             left <<= 1;
//             left -= count[len];
//             if (left < 0) return left;
//         }
//         uint16_t offs[MAX_BITS + 2];
//         offs[1] = 0;
//         for (int len = 1; len < MAX_BITS; ++len) offs[len + 1] = offs[len] + count[len];
//         for (int s = 0; s < n; ++s)
//             if (length[s] != 0) symbol[offs[length[s]]++] = static_cast<uint16_t>(s);
//         return left;
//     }

//     int decode(BitReader& br) const {
//         int code = 0, first = 0, index = 0;
//         for (int len = 1; len <= MAX_BITS; ++len) {
//             code |= br.bit();  // Huffman codes are packed MSB-first
//             int c = count[len];
//             if (code - c < first) return symbol[index + (code - first)];
//             index += c;
//             first += c;
//             first <<= 1;
//             code <<= 1;
//         }
//         throw error("inflate: invalid Huffman code");
//     }
// };

// inline void inflate_codes(BitReader& br, std::vector<uint8_t>& out, const Huffman& lit,
//                           const Huffman& dist) {
//     for (;;) {
//         int sym = lit.decode(br);
//         if (sym < 256) {
//             out.push_back(static_cast<uint8_t>(sym));
//         } else if (sym == 256) {
//             return;
//         } else {
//             sym -= 257;
//             if (sym >= 29) throw error("inflate: invalid length symbol");
//             size_t len = LBASE[sym] + br.bits(LEXT[sym]);
//             int ds = dist.decode(br);
//             if (ds >= 30) throw error("inflate: invalid distance symbol");
//             size_t d = DBASE[ds] + br.bits(DEXT[ds]);
//             if (d > out.size()) throw error("inflate: distance too far back");
//             size_t from = out.size() - d;
//             out.reserve(out.size() + len);
//             for (size_t i = 0; i < len; ++i) out.push_back(out[from + i]);  // may overlap
//         }
//     }
// }

// inline void inflate_stored(BitReader& br, std::vector<uint8_t>& out) {
//     br.align();
//     uint32_t len = br.byte();
//     len |= static_cast<uint32_t>(br.byte()) << 8;
//     uint32_t nlen = br.byte();
//     nlen |= static_cast<uint32_t>(br.byte()) << 8;
//     if ((len ^ 0xFFFFu) != nlen) throw error("inflate: stored block LEN/NLEN mismatch");
//     if (br.avail() < len) throw error("inflate: unexpected end of input");
//     out.insert(out.end(), br.cur(), br.cur() + len);
//     br.skip(len);
// }

// inline void inflate_fixed(BitReader& br, std::vector<uint8_t>& out) {
//     uint8_t l[288];
//     int i = 0;
//     for (; i < 144; ++i) l[i] = 8;
//     for (; i < 256; ++i) l[i] = 9;
//     for (; i < 280; ++i) l[i] = 7;
//     for (; i < 288; ++i) l[i] = 8;
//     Huffman lit, dist;
//     lit.build(l, 288);
//     uint8_t d[30];
//     std::memset(d, 5, sizeof d);
//     dist.build(d, 30);
//     inflate_codes(br, out, lit, dist);
// }

// inline void inflate_dynamic(BitReader& br, std::vector<uint8_t>& out) {
//     int nlen = static_cast<int>(br.bits(5)) + 257;  // HLIT
//     int ndist = static_cast<int>(br.bits(5)) + 1;   // HDIST
//     int ncode = static_cast<int>(br.bits(4)) + 4;   // HCLEN
//     if (nlen > 286 || ndist > 30) throw error("inflate: bad HLIT/HDIST");

//     uint8_t lengths[320] = {0};
//     for (int i = 0; i < ncode; ++i) lengths[CL_ORDER[i]] = static_cast<uint8_t>(br.bits(3));
//     Huffman cl;
//     if (cl.build(lengths, 19) != 0) throw error("inflate: bad code-length code");

//     const int total = nlen + ndist;
//     int idx = 0;
//     while (idx < total) {
//         int sym = cl.decode(br);
//         if (sym < 16) {
//             lengths[idx++] = static_cast<uint8_t>(sym);
//         } else {
//             uint8_t val = 0;
//             int rep;
//             if (sym == 16) {
//                 if (idx == 0) throw error("inflate: repeat with no previous length");
//                 val = lengths[idx - 1];
//                 rep = 3 + static_cast<int>(br.bits(2));
//             } else if (sym == 17) {
//                 rep = 3 + static_cast<int>(br.bits(3));
//             } else {
//                 rep = 11 + static_cast<int>(br.bits(7));
//             }
//             if (idx + rep > total) throw error("inflate: too many code lengths");
//             while (rep--) lengths[idx++] = val;
//         }
//     }
//     if (lengths[256] == 0) throw error("inflate: no end-of-block code");

//     Huffman lit, dist;
//     int err = lit.build(lengths, nlen);
//     if (err < 0 || (err > 0 && nlen - lit.count[0] != 1)) throw error("inflate: bad lit/len code");
//     err = dist.build(lengths + nlen, ndist);
//     if (err < 0 || (err > 0 && ndist - dist.count[0] != 1)) throw error("inflate: bad distance code");
//     inflate_codes(br, out, lit, dist);
// }

// // ============================================================================
// //  Encoder
// // ============================================================================

// struct Tables {
//     uint8_t lcode[MAX_MATCH + 1];
//     uint8_t dcode[WINDOW + 1];
//     Tables() {
//         for (int c = 0; c < 29; ++c)
//             for (int l = LBASE[c]; l < LBASE[c] + (1 << LEXT[c]) && l <= MAX_MATCH; ++l)
//                 lcode[l] = static_cast<uint8_t>(c);  // c=28 overrides 258 set by c=27
//         for (int c = 0; c < 30; ++c)
//             for (int d = DBASE[c]; d < DBASE[c] + (1 << DEXT[c]) && d <= WINDOW; ++d)
//                 dcode[d] = static_cast<uint8_t>(c);
//     }
// };
// inline const Tables& tables() {
//     static const Tables t;
//     return t;
// }

// // Length-limited Huffman code lengths for the given frequencies.
// // Always returns a valid, (nearly always complete) prefix code with >= 2 symbols.
// inline std::vector<uint8_t> build_lengths(const std::vector<uint32_t>& freq, int limit) {
//     const size_t N = freq.size();
//     std::vector<uint8_t> len(N, 0);

//     std::vector<size_t> used;
//     for (size_t i = 0; i < N; ++i)
//         if (freq[i]) used.push_back(i);

//     if (used.size() < 2) {  // give a degenerate alphabet two 1-bit codes
//         size_t a = used.empty() ? 0 : used[0];
//         size_t b = (a == 0) ? 1 : 0;
//         len[a] = len[b] = 1;
//         return len;
//     }

//     // Classic Huffman via min-heap. Leaves are 0..m-1, internal nodes follow.
//     const size_t m = used.size();
//     using Item = std::pair<uint64_t, size_t>;
//     std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
//     std::vector<size_t> parent(2 * m - 1, 0);
//     for (size_t i = 0; i < m; ++i) pq.push({freq[used[i]], i});
//     size_t next = m;
//     while (pq.size() > 1) {
//         Item a = pq.top(); pq.pop();
//         Item b = pq.top(); pq.pop();
//         parent[a.second] = parent[b.second] = next;
//         pq.push({a.first + b.first, next});
//         ++next;
//     }
//     std::vector<int> depth(2 * m - 1, 0);
//     for (size_t i = 2 * m - 2; i-- > 0;) depth[i] = depth[parent[i]] + 1;  // root = 2m-2, depth 0

//     bool clamped = false;
//     for (size_t i = 0; i < m; ++i) {
//         int d = depth[i];
//         if (d > limit) { d = limit; clamped = true; }
//         len[used[i]] = static_cast<uint8_t>(d);
//     }

//     if (clamped) {
//         // Restore the Kraft inequality after clamping, then tighten again.
//         const uint64_t full = 1ull << limit;
//         uint64_t K = 0;
//         for (size_t s : used) K += 1ull << (limit - len[s]);
//         while (K > full) {
//             size_t best = N;
//             for (size_t s : used)
//                 if (len[s] < limit && (best == N || len[s] > len[best] ||
//                                        (len[s] == len[best] && freq[s] < freq[best])))
//                     best = s;
//             ++len[best];
//             K -= 1ull << (limit - len[best]);
//         }
//         std::vector<size_t> order = used;
//         std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return freq[a] > freq[b]; });
//         bool changed = true;
//         while (changed) {
//             changed = false;
//             for (size_t s : order) {
//                 if (len[s] > 1 && K + (1ull << (limit - len[s])) <= full) {
//                     K += 1ull << (limit - len[s]);
//                     --len[s];
//                     changed = true;
//                 }
//             }
//         }
//     }
//     return len;
// }

// // Canonical codes (RFC 1951 3.2.2), returned bit-reversed so they can be emitted LSB-first.
// inline std::vector<uint16_t> assign_codes(const std::vector<uint8_t>& len) {
//     uint16_t bl_count[MAX_BITS + 1] = {0};
//     for (uint8_t l : len) ++bl_count[l];
//     bl_count[0] = 0;
//     uint16_t next_code[MAX_BITS + 2] = {0};
//     uint32_t code = 0;
//     for (int b = 1; b <= MAX_BITS; ++b) {
//         code = (code + bl_count[b - 1]) << 1;
//         next_code[b] = static_cast<uint16_t>(code);
//     }
//     std::vector<uint16_t> out(len.size(), 0);
//     for (size_t i = 0; i < len.size(); ++i) {
//         if (!len[i]) continue;
//         uint32_t c = next_code[len[i]]++, r = 0;
//         for (int k = 0; k < len[i]; ++k) { r = (r << 1) | (c & 1); c >>= 1; }
//         out[i] = static_cast<uint16_t>(r);
//     }
//     return out;
// }

// struct Token {
//     uint16_t a;  // literal byte, or match length
//     uint16_t d;  // 0 => literal, otherwise match distance
// };

// class Encoder {
// public:
//     Encoder(const uint8_t* data, size_t n, int level) : d_(data), n_(n) {
//         static const int chains[10] = {0, 4, 8, 16, 32, 64, 128, 256, 512, 1024};
//         level_ = std::max(0, std::min(9, level));
//         max_chain_ = chains[level_ ? level_ : 1];
//         lazy_ = level_ >= 4;
//     }

//     std::vector<uint8_t> run() {
//         if (level_ == 0) return stored_only();
//         out_.reserve(n_ / 2 + 64);
//         head_.assign(1 << 15, -1);
//         prev_.assign(WINDOW, -1);

//         ptrdiff_t i = 0, n = static_cast<ptrdiff_t>(n_);
//         Match pending{0, 0};
//         bool have = false;
//         while (i < n) {
//             if (toks_.size() >= 32768) flush_block(false);
//             Match m = have ? pending : find(i);
//             have = false;
//             insert(i);
//             if (m.len >= MIN_MATCH) {
//                 if (lazy_ && m.len < 32 && i + 1 < n) {
//                     Match nx = find(i + 1);
//                     if (nx.len > m.len) {  // a longer match starts one byte later
//                         add_lit(d_[i]);
//                         ++i;
//                         pending = nx;
//                         have = true;
//                         continue;
//                     }
//                 }
//                 add_match(m.len, m.dist);
//                 for (int k = 1; k < m.len; ++k) insert(i + k);
//                 i += m.len;
//             } else {
//                 add_lit(d_[i]);
//                 ++i;
//             }
//         }
//         flush_block(true);
//         if (nb_ > 0) put_bits(0, 8 - nb_);
//         return std::move(out_);
//     }

// private:
//     struct Match { int len, dist; };

//     const uint8_t* d_;
//     size_t n_;
//     int level_, max_chain_;
//     bool lazy_;
//     std::vector<uint8_t> out_;
//     uint64_t acc_ = 0;
//     int nb_ = 0;

//     std::vector<int32_t> head_, prev_;
//     std::vector<Token> toks_;
//     size_t blk_start_ = 0, blk_raw_ = 0;

//     // ---- bit output (LSB-first) ----
//     void put_bits(uint32_t v, int n) {
//         acc_ |= static_cast<uint64_t>(v) << nb_;
//         nb_ += n;
//         while (nb_ >= 8) {
//             out_.push_back(static_cast<uint8_t>(acc_ & 0xFF));
//             acc_ >>= 8;
//             nb_ -= 8;
//         }
//     }

//     // ---- LZ77 ----
//     static uint32_t hash3(const uint8_t* p) {
//         return ((static_cast<uint32_t>(p[0]) << 10) ^ (static_cast<uint32_t>(p[1]) << 5) ^ p[2]) & 0x7FFF;
//     }
//     void insert(ptrdiff_t pos) {
//         if (pos + MIN_MATCH > static_cast<ptrdiff_t>(n_)) return;
//         uint32_t h = hash3(d_ + pos);
//         prev_[pos & (WINDOW - 1)] = head_[h];
//         head_[h] = static_cast<int32_t>(pos);
//     }
//     Match find(ptrdiff_t i) const {
//         ptrdiff_t n = static_cast<ptrdiff_t>(n_);
//         if (i + MIN_MATCH > n) return {0, 0};
//         int maxlen = static_cast<int>(std::min<ptrdiff_t>(MAX_MATCH, n - i));
//         int best = 0, bdist = 0, chain = max_chain_;
//         ptrdiff_t cand = head_[hash3(d_ + i)];
//         while (cand >= 0 && chain-- > 0) {
//             ptrdiff_t dist = i - cand;
//             if (dist > WINDOW) break;
//             if (best == 0 || d_[cand + best] == d_[i + best]) {
//                 int l = 0;
//                 while (l < maxlen && d_[cand + l] == d_[i + l]) ++l;
//                 if (l > best) {
//                     best = l;
//                     bdist = static_cast<int>(dist);
//                     if (best >= maxlen) break;
//                 }
//             }
//             ptrdiff_t nxt = prev_[cand & (WINDOW - 1)];
//             if (nxt >= cand) break;  // stale ring-buffer entry
//             cand = nxt;
//         }
//         if (best < MIN_MATCH || (best == MIN_MATCH && bdist > 4096)) return {0, 0};
//         return {best, bdist};
//     }
//     void add_lit(uint8_t c) { toks_.push_back({c, 0}); ++blk_raw_; }
//     void add_match(int len, int dist) {
//         toks_.push_back({static_cast<uint16_t>(len), static_cast<uint16_t>(dist)});
//         blk_raw_ += len;
//     }

//     // ---- block emission ----
//     std::vector<uint8_t> stored_only() {
//         size_t pos = 0;
//         do {
//             size_t len = std::min<size_t>(65535, n_ - pos);
//             bool fin = pos + len >= n_;
//             write_stored(pos, len, fin);
//             pos += len;
//         } while (pos < n_);
//         return std::move(out_);
//     }

//     void write_stored(size_t start, size_t len, bool fin) {
//         put_bits(fin ? 1 : 0, 1);
//         put_bits(0, 2);
//         if (nb_ > 0) put_bits(0, 8 - nb_);
//         out_.push_back(len & 0xFF);
//         out_.push_back((len >> 8) & 0xFF);
//         out_.push_back(~len & 0xFF);
//         out_.push_back((~len >> 8) & 0xFF);
//         out_.insert(out_.end(), d_ + start, d_ + start + len);
//     }

//     struct RLItem { uint8_t sym, extra, ebits; };

//     void flush_block(bool fin) {
//         const Tables& T = tables();
//         std::vector<uint32_t> lf(286, 0), df(30, 0);
//         for (const Token& t : toks_) {
//             if (t.d == 0) ++lf[t.a];
//             else { ++lf[257 + T.lcode[t.a]]; ++df[T.dcode[t.d]]; }
//         }
//         lf[256] = 1;  // end-of-block

//         auto data_bits = [&](const std::vector<uint8_t>& ll, const std::vector<uint8_t>& dl) {
//             uint64_t bits = 0;
//             for (size_t s = 0; s < 286; ++s)
//                 if (lf[s]) bits += static_cast<uint64_t>(lf[s]) * (ll[s] + (s >= 257 ? LEXT[s - 257] : 0));
//             for (size_t s = 0; s < 30; ++s)
//                 if (df[s]) bits += static_cast<uint64_t>(df[s]) * (dl[s] + DEXT[s]);
//             return bits;
//         };

//         // Dynamic code
//         std::vector<uint8_t> ll = build_lengths(lf, MAX_BITS), dl = build_lengths(df, MAX_BITS);
//         size_t hlit = 286, hdist = 30;
//         while (hlit > 257 && ll[hlit - 1] == 0) --hlit;
//         while (hdist > 1 && dl[hdist - 1] == 0) --hdist;

//         std::vector<uint8_t> seq(ll.begin(), ll.begin() + hlit);
//         seq.insert(seq.end(), dl.begin(), dl.begin() + hdist);
//         std::vector<RLItem> items;
//         for (size_t i = 0; i < seq.size();) {
//             uint8_t v = seq[i];
//             size_t run = 1;
//             while (i + run < seq.size() && seq[i + run] == v) ++run;
//             i += run;
//             if (v == 0) {
//                 size_t r = run;
//                 while (r >= 11) { size_t t = std::min<size_t>(r, 138); items.push_back({18, uint8_t(t - 11), 7}); r -= t; }
//                 if (r >= 3) { items.push_back({17, uint8_t(r - 3), 3}); r = 0; }
//                 while (r > 0) { items.push_back({0, 0, 0}); --r; }
//             } else {
//                 items.push_back({v, 0, 0});
//                 size_t r = run - 1;
//                 while (r >= 3) { size_t t = std::min<size_t>(r, 6); items.push_back({16, uint8_t(t - 3), 2}); r -= t; }
//                 while (r > 0) { items.push_back({v, 0, 0}); --r; }
//             }
//         }
//         std::vector<uint32_t> cf(19, 0);
//         for (auto& it : items) ++cf[it.sym];
//         std::vector<uint8_t> cl = build_lengths(cf, MAX_CL_BITS);
//         size_t hclen = 19;
//         while (hclen > 4 && cl[CL_ORDER[hclen - 1]] == 0) --hclen;

//         uint64_t dyn_bits = 3 + 5 + 5 + 4 + 3 * hclen + data_bits(ll, dl);
//         for (auto& it : items) dyn_bits += cl[it.sym] + it.ebits;

//         // Fixed code
//         std::vector<uint8_t> fl(288), fd(32, 5);
//         for (int i = 0; i < 288; ++i) fl[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
//         uint64_t fixed_bits = 3 + data_bits(fl, fd);

//         // Stored
//         uint64_t stored_bits = UINT64_MAX;
//         if (blk_raw_ <= 65535) {
//             int pad = (8 - (nb_ + 3) % 8) % 8;
//             stored_bits = 3 + pad + 32 + 8ull * blk_raw_;
//         }

//         if (stored_bits <= fixed_bits && stored_bits <= dyn_bits) {
//             write_stored(blk_start_, blk_raw_, fin);
//         } else if (fixed_bits <= dyn_bits) {
//             put_bits(fin ? 1 : 0, 1);
//             put_bits(1, 2);  // BTYPE = 01
//             write_tokens(assign_codes(fl), fl, assign_codes(fd), fd);
//         } else {
//             put_bits(fin ? 1 : 0, 1);
//             put_bits(2, 2);  // BTYPE = 10
//             put_bits(static_cast<uint32_t>(hlit - 257), 5);
//             put_bits(static_cast<uint32_t>(hdist - 1), 5);
//             put_bits(static_cast<uint32_t>(hclen - 4), 4);
//             for (size_t i = 0; i < hclen; ++i) put_bits(cl[CL_ORDER[i]], 3);
//             std::vector<uint16_t> clc = assign_codes(cl);
//             for (auto& it : items) {
//                 put_bits(clc[it.sym], cl[it.sym]);
//                 if (it.ebits) put_bits(it.extra, it.ebits);
//             }
//             write_tokens(assign_codes(ll), ll, assign_codes(dl), dl);
//         }

//         blk_start_ += blk_raw_;
//         blk_raw_ = 0;
//         toks_.clear();
//     }

//     void write_tokens(const std::vector<uint16_t>& lc, const std::vector<uint8_t>& ll,
//                       const std::vector<uint16_t>& dc, const std::vector<uint8_t>& dl) {
//         const Tables& T = tables();
//         for (const Token& t : toks_) {
//             if (t.d == 0) {
//                 put_bits(lc[t.a], ll[t.a]);
//             } else {
//                 int c = T.lcode[t.a];
//                 put_bits(lc[257 + c], ll[257 + c]);
//                 if (LEXT[c]) put_bits(t.a - LBASE[c], LEXT[c]);
//                 int dcd = T.dcode[t.d];
//                 put_bits(dc[dcd], dl[dcd]);
//                 if (DEXT[dcd]) put_bits(t.d - DBASE[dcd], DEXT[dcd]);
//             }
//         }
//         put_bits(lc[256], ll[256]);  // end-of-block
//     }
// };

// }  // namespace detail

// // ============================================================================
// //  Public API
// // ============================================================================

// inline std::vector<uint8_t> decompress(const uint8_t* data, size_t n, size_t* consumed = nullptr) {
//     detail::BitReader br(data, n);
//     std::vector<uint8_t> out;
//     int last;
//     do {
//         last = br.bit();
//         switch (br.bits(2)) {
//             case 0: detail::inflate_stored(br, out); break;
//             case 1: detail::inflate_fixed(br, out); break;
//             case 2: detail::inflate_dynamic(br, out); break;
//             default: throw error("inflate: reserved block type 3");
//         }
//     } while (!last);
//     if (consumed) *consumed = br.pos();
//     return out;
// }

// inline std::vector<uint8_t> decompress(const std::vector<uint8_t>& v, size_t* consumed = nullptr) {
//     return decompress(v.data(), v.size(), consumed);
// }

// // level: 0 = stored only, 1 (fastest) .. 9 (smallest). Default 6.
// inline std::vector<uint8_t> compress(const uint8_t* data, size_t n, int level = 6) {
//     return detail::Encoder(data, n, level).run();
// }

// inline std::vector<uint8_t> compress(const std::vector<uint8_t>& v, int level = 6) {
//     return compress(v.data(), v.size(), level);
// }

// }  // namespace deflate
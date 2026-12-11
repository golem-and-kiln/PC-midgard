using System;
using System.Collections.Generic;
using System.IO;

namespace MidgardPatcher {
    /// <summary>
    /// Pure C# RFC 3284 VCDIFF (.xdelta) decoder (default code table, no secondary compression).
    /// </summary>
    public static class VcdiffDecoder {
        private enum InstKind {
            None = 0,
            Run = 1,
            Add = 2,
            Copy = 3
        }

        private struct InstOp {
            public InstKind Kind;
            public int Size;
            public int Mode;
        }

        private struct InstPair {
            public InstOp First;
            public InstOp Second;
        }

        private static readonly InstPair[] DEFAULT_TABLE = BuildDefaultTable();

        private static InstPair[] BuildDefaultTable() {
            List<InstPair> tbl = new List<InstPair>(256);

            // 0: RUN 0
            InstPair p0 = new InstPair();
            p0.First = new InstOp { Kind = InstKind.Run, Size = 0, Mode = 0 };
            tbl.Add(p0);

            // 1..18: ADD 0..17
            for (int s = 0; s < 18; s++) {
                InstPair p = new InstPair();
                p.First = new InstOp { Kind = InstKind.Add, Size = s, Mode = 0 };
                tbl.Add(p);
            }

            // 19..162: COPY mode 0..8, size 0, 4..18
            for (int mode = 0; mode < 9; mode++) {
                InstPair pz = new InstPair();
                pz.First = new InstOp { Kind = InstKind.Copy, Size = 0, Mode = mode };
                tbl.Add(pz);
                for (int s = 4; s <= 18; s++) {
                    InstPair ps = new InstPair();
                    ps.First = new InstOp { Kind = InstKind.Copy, Size = s, Mode = mode };
                    tbl.Add(ps);
                }
            }

            // 163..234: ADD(1..4) + COPY(4..6, mode 0..5)
            for (int mode = 0; mode < 6; mode++) {
                for (int a = 1; a <= 4; a++) {
                    for (int c = 4; c <= 6; c++) {
                        InstPair p = new InstPair();
                        p.First = new InstOp { Kind = InstKind.Add, Size = a, Mode = 0 };
                        p.Second = new InstOp { Kind = InstKind.Copy, Size = c, Mode = mode };
                        tbl.Add(p);
                    }
                }
            }

            // 235..246: ADD(1..4) + COPY(4, mode 6..8)
            for (int mode = 6; mode <= 8; mode++) {
                for (int a = 1; a <= 4; a++) {
                    InstPair p = new InstPair();
                    p.First = new InstOp { Kind = InstKind.Add, Size = a, Mode = 0 };
                    p.Second = new InstOp { Kind = InstKind.Copy, Size = 4, Mode = mode };
                    tbl.Add(p);
                }
            }

            // 247..255: COPY(4, mode 0..8) + ADD(1)
            for (int mode = 0; mode < 9; mode++) {
                InstPair p = new InstPair();
                p.First = new InstOp { Kind = InstKind.Copy, Size = 4, Mode = mode };
                p.Second = new InstOp { Kind = InstKind.Add, Size = 1, Mode = 0 };
                tbl.Add(p);
            }

            return tbl.ToArray();
        }

        private static int ReadVarInt(byte[] buf, ref int pos) {
            int val = 0;
            while (true) {
                if (pos >= buf.Length) throw new InvalidDataException("Unexpected EOF reading VCDIFF integer.");
                byte b = buf[pos++];
                val = (val << 7) | (b & 0x7f);
                if ((b & 0x80) == 0) return val;
            }
        }

        private static uint Adler32(byte[] data, int offset, int count) {
            const uint MOD = 65521u;
            uint a = 1u;
            uint b = 0u;
            for (int i = 0; i < count; i++) {
                a = (a + data[offset + i]) % MOD;
                b = (b + a) % MOD;
            }
            return (b << 16) | a;
        }

        public static byte[] Apply(byte[] src, byte[] patch) {
            if (patch == null || patch.Length < 5 ||
                patch[0] != 0xd6 || patch[1] != 0xc3 || patch[2] != 0xc4 || patch[3] != 0x00) {
                throw new InvalidDataException("Not a valid RFC 3284 VCDIFF (.xdelta) file.");
            }
            int pos = 4;
            byte hdrInd = patch[pos++];
            if ((hdrInd & 0x01) != 0 || (hdrInd & 0x02) != 0) {
                throw new NotSupportedException("VCDIFF secondary header compression or custom code tables are not supported.");
            }
            if ((hdrInd & 0x04) != 0) {
                int appLen = ReadVarInt(patch, ref pos);
                pos += appLen;
            }

            List<byte> outAll = new List<byte>();

            while (pos < patch.Length) {
                byte winInd = patch[pos++];
                int sLen = 0;
                int sPos = 0;
                byte[] srcSeg;
                if ((winInd & 0x01) != 0) {
                    sLen = ReadVarInt(patch, ref pos);
                    sPos = ReadVarInt(patch, ref pos);
                    if (sPos < 0 || sPos + sLen > src.Length) {
                        throw new InvalidDataException("VCDIFF source segment out of bounds for input file.");
                    }
                    srcSeg = new byte[sLen];
                    Buffer.BlockCopy(src, sPos, srcSeg, 0, sLen);
                } else if ((winInd & 0x02) != 0) {
                    sLen = ReadVarInt(patch, ref pos);
                    sPos = ReadVarInt(patch, ref pos);
                    if (sPos < 0 || sPos + sLen > outAll.Count) {
                        throw new InvalidDataException("VCDIFF target segment out of bounds.");
                    }
                    srcSeg = new byte[sLen];
                    outAll.CopyTo(sPos, srcSeg, 0, sLen);
                } else {
                    srcSeg = new byte[0];
                }

                int deltaLen = ReadVarInt(patch, ref pos);
                int winEnd = pos + deltaLen;
                int tgtLen = ReadVarInt(patch, ref pos);
                byte deltaInd = patch[pos++];
                if (deltaInd != 0) {
                    throw new NotSupportedException("VCDIFF secondary section compression is not supported.");
                }

                int dataLen = ReadVarInt(patch, ref pos);
                int instLen = ReadVarInt(patch, ref pos);
                int addrLen = ReadVarInt(patch, ref pos);

                bool hasAdler = (winInd & 0x04) != 0;
                uint expectedAdler = 0;
                if (hasAdler) {
                    expectedAdler = ((uint)patch[pos] << 24) |
                                    ((uint)patch[pos + 1] << 16) |
                                    ((uint)patch[pos + 2] << 8) |
                                    (uint)patch[pos + 3];
                    pos += 4;
                }

                int dataStart = pos; pos += dataLen;
                int instStart = pos; pos += instLen;
                int addrStart = pos; pos += addrLen;
                if (pos != winEnd) {
                    throw new InvalidDataException("VCDIFF window length mismatch.");
                }

                int dp = dataStart;
                int ip = instStart;
                int ipEnd = instStart + instLen;
                int ap = addrStart;

                int[] near = new int[4];
                int nextNear = 0;
                int[] same = new int[3 * 256];

                byte[] tgt = new byte[tgtLen];
                int tgtPos = 0;

                Func<int, int, int> decodeAddr = delegate(int here, int mode) {
                    int addr;
                    if (mode == 0) {
                        addr = ReadVarInt(patch, ref ap);
                    } else if (mode == 1) {
                        int d = ReadVarInt(patch, ref ap);
                        addr = here - d;
                    } else if (mode < 6) {
                        int d = ReadVarInt(patch, ref ap);
                        addr = near[mode - 2] + d;
                    } else {
                        int m = mode - 6;
                        byte b = patch[ap++];
                        addr = same[m * 256 + b];
                    }
                    near[nextNear] = addr;
                    nextNear = (nextNear + 1) & 3;
                    same[addr % (3 * 256)] = addr;
                    return addr;
                };

                while (ip < ipEnd) {
                    byte opcode = patch[ip++];
                    InstPair pair = DEFAULT_TABLE[opcode];
                    for (int pass = 0; pass < 2; pass++) {
                        InstOp inst = (pass == 0) ? pair.First : pair.Second;
                        if (inst.Kind == InstKind.None) continue;
                        int size = inst.Size;
                        if (size == 0) size = ReadVarInt(patch, ref ip);

                        if (inst.Kind == InstKind.Add) {
                            Buffer.BlockCopy(patch, dp, tgt, tgtPos, size);
                            dp += size;
                            tgtPos += size;
                        } else if (inst.Kind == InstKind.Run) {
                            byte val = patch[dp++];
                            for (int k = 0; k < size; k++) tgt[tgtPos++] = val;
                        } else if (inst.Kind == InstKind.Copy) {
                            int here = sLen + tgtPos;
                            int addr = decodeAddr(here, inst.Mode);
                            for (int k = 0; k < size; k++) {
                                int p = addr + k;
                                if (p < sLen) {
                                    tgt[tgtPos++] = srcSeg[p];
                                } else {
                                    tgt[tgtPos++] = tgt[p - sLen];
                                }
                            }
                        }
                    }
                }

                if (tgtPos != tgtLen) {
                    throw new InvalidDataException("VCDIFF decoded target length mismatch.");
                }
                if (hasAdler) {
                    uint actualAdler = Adler32(tgt, 0, tgtLen);
                    if (actualAdler != expectedAdler) {
                        throw new InvalidDataException(string.Format(
                            "VCDIFF Adler-32 checksum mismatch: expected 0x{0:X8}, got 0x{1:X8}. Source file may be wrong version.",
                            expectedAdler, actualAdler));
                    }
                }
                outAll.AddRange(tgt);
            }

            return outAll.ToArray();
        }
    }
}

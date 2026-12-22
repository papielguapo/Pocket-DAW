using System;
using System.IO;
using System.Linq;

// Compile with the Studio sources and /target:exe /main:StudioAudioTests.
// Run from the repository root with an optional path to a full 79-slot ROM.
static class StudioAudioTests {
    public static int Main(string[] args) {
        if (args.Length > 1) {
            Console.Error.WriteLine("Usage: StudioAudioTests.exe [path-to-ROM]");
            return 2;
        }
        try {
            Kit.CheckStudioAudio(args.Length == 0 ? Path.Combine("build", "pocket-daw.gb") : args[0]);
            Console.WriteLine("PASS 79 slots on CGB and DMG, isolated edits, neutral copy, reverse, " +
                "thumbnails, trim, padding, gain, silence, fades, reload, legacy layouts and invalid inputs");
            return 0;
        } catch (Exception ex) {
            Console.Error.WriteLine("FAIL Studio audio: " + ex);
            return 1;
        }
    }
}

partial class Kit {
    const int AudioSlotCount = 79;
    const int StartupSlot = 6;

    static void RequireAudio(bool condition, string message) {
        if (!condition) throw new InvalidOperationException(message);
    }

    static void ExpectAudioRange(string parameter, Action action) {
        try {
            action();
        } catch (ArgumentOutOfRangeException ex) {
            RequireAudio(ex.ParamName == parameter, "Expected rejection of " + parameter + ", got " + ex.ParamName);
            return;
        }
        throw new InvalidOperationException("Accepted invalid " + parameter);
    }

    static void ExpectDamagedAudioRom(string description, Action action) {
        try {
            action();
        } catch (Exception ex) {
            // Kit.Check uses a plain Exception. A bounds fault must fail the test.
            if (ex.GetType() != typeof(Exception)) throw;
            return;
        }
        throw new InvalidOperationException("Accepted " + description);
    }

    static void RefreshAudioFixtureChecksum(byte[] data) {
        int sum = Sum(data);
        data[334] = (byte)(sum >> 8);
        data[335] = (byte)(sum & 255);
    }

    static void CheckAudioSlot(byte[] source, int slot) {
        string label = "Slot " + slot;
        byte[] before = (byte[])source.Clone();
        byte[] neutral = EditPcm(source, slot, 0, 1000, 100, false, 0, 0);
        RequireAudio(!Object.ReferenceEquals(source, neutral) && neutral.SequenceEqual(before),
            label + " neutral edit must return an independent, byte-identical copy");

        byte[] reversed = EditPcm(source, slot, 0, 1000, 100, true, 0, 0);
        RequireAudio(source.SequenceEqual(before), label + " changed the input ROM");
        RequireAudio(Sum(reversed) == 256 * reversed[334] + reversed[335], label + " checksum");
        for (int model = 0; model < 2; model++) {
            string context = label + (model == 0 ? " CGB" : " DMG");
            int entry = E(slot, model);
            int start = Base(slot) + U(source, entry);
            int size = U(source, entry + 2);
            // Decode in playback order, independent of the Studio preview routine.
            byte[] expected = Enumerable.Range(0, size * 2)
                .Select(i => (byte)(((source[start + i / 2] >> (i % 2 == 0 ? 4 : 0)) & 15) * 16))
                .ToArray();
            RequireAudio(SlotPcm(source, slot, model).SequenceEqual(expected), context + " decode");
            RequireAudio(SlotPcm(reversed, slot, model).SequenceEqual(expected.Reverse()), context + " reverse");
            for (int other = 0; other < AudioSlotCount; other++) {
                if (other == slot) continue;
                RequireAudio(SlotPcm(source, other, model).SequenceEqual(SlotPcm(reversed, other, model)),
                    context + " changed slot " + other);
            }

            // The browser stores one 16-point CGB thumbnail per sound, except startup.
            if (model != 0 || slot == StartupSlot) continue;
            int kind = slot < 6 ? slot : (slot - 7) % 6;
            int variant = slot < 6 ? 0 : 1 + (slot - 7) / 6;
            int thumbnail = 12 * 16384 + (source[0x21ff7] == '1' ? 0x2400 : 0x36e0) + kind * 208 + variant * 16;
            for (int point = 0; point < 16; point++) {
                int index = start + point * Math.Min(size, 96) / 16;
                RequireAudio(reversed[thumbnail + point] == (reversed[index] >> 4),
                    context + " thumbnail point " + point);
            }
        }
    }

    static void CheckAudioReload(byte[] source) {
        byte[] edited = source;
        for (int slot = 0; slot < AudioSlotCount; slot++)
            edited = EditPcm(edited, slot, 125, 875, 140, true, 25, 30);

        string dir = Path.Combine("build", "rc6audio", Guid.NewGuid().ToString("N"));
        string file = Path.Combine(dir, "all-slots.gb");
        Directory.CreateDirectory(dir);
        try {
            File.WriteAllBytes(file, edited);
            byte[] loaded = ReadRom(file);
            RequireAudio(loaded.SequenceEqual(edited), "Reload changed the edited ROM");
            for (int slot = 0; slot < AudioSlotCount; slot++) {
                for (int model = 0; model < 2; model++) {
                    byte[] pcm = SlotPcm(loaded, slot, model);
                    RequireAudio(pcm[0] == 128 && pcm[pcm.Length - 1] == 128,
                        "Fade endpoints in slot " + slot + (model == 0 ? " CGB" : " DMG"));
                }
            }
        } finally {
            File.Delete(file);
            Directory.Delete(dir);
        }
    }

    static void CheckAudioEdges(byte[] source) {
        byte[] fixture = (byte[])source.Clone();
        byte[] packed = { 0x12, 0x34, 0xAB, 0xCD };
        for (int model = 0; model < 2; model++) {
            int entry = E(StartupSlot, model);
            fixture[entry + 2] = (byte)packed.Length;
            fixture[entry + 3] = 0;
            Array.Copy(packed, 0, fixture, Base(StartupSlot) + U(fixture, entry), packed.Length);
        }
        RefreshAudioFixtureChecksum(fixture);
        byte[] cut = EditPcm(fixture, StartupSlot, 125, 750, 100, true, 0, 0);
        byte[] loud = EditPcm(fixture, StartupSlot, 0, 1000, 400, false, 0, 0);
        byte[] quiet = EditPcm(fixture, StartupSlot, 0, 1000, 0, false, 0, 0);
        byte[] single = EditPcm(fixture, StartupSlot, 1, 2, 100, false, 0, 0);
        for (int model = 0; model < 2; model++) {
            string context = model == 0 ? "CGB " : "DMG ";
            RequireAudio(SlotPcm(cut, StartupSlot, model).SequenceEqual(new byte[] { 176, 160, 64, 48, 32, 128 }),
                context + "trim, reverse and pad");
            RequireAudio(SlotPcm(loud, StartupSlot, model).SequenceEqual(new byte[] { 0, 0, 0, 0, 240, 240, 240, 240 }),
                context + "gain saturation");
            RequireAudio(SlotPcm(quiet, StartupSlot, model).All(sample => sample == 128), context + "zero gain");
            RequireAudio(SlotPcm(single, StartupSlot, model).SequenceEqual(new byte[] { 16, 128 }),
                context + "one sample with silent padding");
        }
    }

    static void CheckLegacyAudioLayouts(byte[] source) {
        // Simulate the smaller layouts by keeping just their banks.
        foreach (int length in new[] { 65536, 131072, 262144 }) {
            byte[] legacy = source.Take(length).ToArray();
            RefreshAudioFixtureChecksum(legacy);
            int limit = length == 65536 ? 7 : length == 131072 ? 67 : AudioSlotCount;
            byte[] result = EditPcm(legacy, limit - 1, 200, 600, 90, true, 50, 5);
            ExpectAudioRange("n", () => SlotPcm(legacy, limit, 0));
            RequireAudio(Sum(result) == 256 * result[334] + result[335], "Checksum for layout " + length);
        }
        // Probe both signatures, guarding every byte of bank 12 outside
        // the intended thumbnail. Exercise the first and last entries.
        foreach (bool old in new[] { true, false }) {
            byte[] fixture = (byte[])source.Clone();
            fixture[0x21ff7] = (byte)(old ? '1' : '2');
            int bank = 12 * 16384, table = bank + (old ? 0x2400 : 0x36e0);
            for (int j = bank; j < bank + 16384; j++) fixture[j] = 0xA5;
            RefreshAudioFixtureChecksum(fixture);
            foreach (int slot in new[] { 0, StartupSlot, AudioSlotCount - 1 }) {
                byte[] result = EditPcm(fixture, slot, 0, 1000, 100, true, 0, 0);
                int thumb = table + (slot == 0 ? 0 : 77 * 16);
                for (int j = bank; j < bank + 16384; j++) {
                    bool inThumb = slot != StartupSlot && j >= thumb && j < thumb + 16;
                    RequireAudio(inThumb ? result[j] < 16 : result[j] == fixture[j], "Wrong thumbnail region");
                }
            }
        }
    }

    static void CheckInvalidAudioInputs(byte[] source) {
        ExpectAudioRange("n", () => SlotPcm(source, -1, 0));
        ExpectAudioRange("n", () => SlotPcm(source, AudioSlotCount, 0));
        ExpectAudioRange("model", () => SlotPcm(source, 0, 2));
        ExpectAudioRange("startPermille", () => EditPcm(source, 3, -1, 123, 100, false, 0, 0));
        ExpectAudioRange("endPermille", () => EditPcm(source, 3, 200, 200, 100, false, 0, 0));
        ExpectAudioRange("endPermille", () => EditPcm(source, 3, 1, 1001, 100, false, 0, 0));
        ExpectAudioRange("gainPercent", () => EditPcm(source, 3, 1, 999, -1, false, 0, 0));
        ExpectAudioRange("gainPercent", () => EditPcm(source, 3, 1, 999, 401, false, 0, 0));
        ExpectAudioRange("fadeInPercent", () => EditPcm(source, 3, 1, 999, 100, false, -1, 0));
        ExpectAudioRange("fadeOutPercent", () => EditPcm(source, 3, 1, 999, 100, false, 0, 101));

        byte[] damaged = (byte[])source.Clone();
        damaged[0x21ff7] = (byte)'9';
        RefreshAudioFixtureChecksum(damaged);
        ExpectDamagedAudioRom("unknown thumbnail layout", () => EditPcm(damaged, 3, 0, 1000, 100, true, 0, 0));
        damaged = (byte[])source.Clone();
        damaged[334] ^= 1;
        ExpectDamagedAudioRom("a bad checksum", () => EditPcm(damaged, 3, 0, 1000, 100, true, 0, 0));
        int entry = E(StartupSlot, 1);
        damaged[entry] = damaged[entry + 1] = 0;
        RefreshAudioFixtureChecksum(damaged);
        ExpectDamagedAudioRom("a bad DMG offset", () => EditPcm(damaged, StartupSlot, 0, 1000, 100, true, 0, 0));
    }

    internal static void CheckStudioAudio(string path) {
        byte[] source = ReadRom(path);
        RequireAudio(Extended(source), "Provide a full ROM containing all 79 audio slots");
        for (int slot = 0; slot < AudioSlotCount; slot++) CheckAudioSlot(source, slot);
        CheckAudioReload(source);
        CheckAudioEdges(source);
        CheckLegacyAudioLayouts(source);
        CheckInvalidAudioInputs(source);
    }
}

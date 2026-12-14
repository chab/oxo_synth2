#include "TestFramework.hpp"

#include "../EditorCore/State.hpp"
#include "../EngineCore/InitPatch.hpp"

using namespace oxo;

namespace {
vst3::PluginState Sample() {
    vst3::PluginState st;
    st.patch = s2::InitPatch();
    st.patch.name = "Zoom test";
    st.patch.values[3] = 77;
    st.volume = 42;
    st.program = {"Factory", 3};
    st.theme = "{\"panel\":\"#112233\"}";
    st.editorZoom = 15000;
    return st;
}
std::string_view TextOf(const std::vector<uint8_t> &blob, const vst3::PluginState &st) {
    const size_t at = 8 + 4 + 4 + 4 + st.program.bank.size() + 4 + st.theme.size();
    return {reinterpret_cast<const char *>(blob.data()) + at, blob.size() - at};
}

// The panel skin (2D flat / 3D rack hardware) rides in the same v4 session
// lines as the editor size, so older readers keep the patch and unknown keys
// survive a round-trip.
OXO_TEST(StateSkinRoundTrip) {
    vst3::PluginState in = Sample();
    in.skin = "3D";
    const std::vector<uint8_t> blob = vst3::EncodeState(in);
    OXO_EXPECT_EQ(int(blob[4]), 4);
    OXO_EXPECT(TextOf(blob, in).find("\noxo.skin=3D\n") != std::string_view::npos);
    vst3::PluginState out;
    OXO_EXPECT(vst3::DecodeState(blob.data(), blob.size(), out));
    OXO_EXPECT(out.skin == "3D");
    OXO_EXPECT(out.otherSession.empty());
    out.skin = "2D";
    const std::vector<uint8_t> back = vst3::EncodeState(out);
    vst3::PluginState again;
    OXO_EXPECT(vst3::DecodeState(back.data(), back.size(), again));
    OXO_EXPECT(again.skin == "2D");
    again.skin = "bogus";
    const std::vector<uint8_t> bad = vst3::EncodeState(again);
    vst3::PluginState clean;
    OXO_EXPECT(vst3::DecodeState(bad.data(), bad.size(), clean));
    OXO_EXPECT(clean.skin.empty());
}
} // namespace

// The editor zoom (per instance, session state) round-trips with the rest,
// in a v4 chunk: 1.1.9 and older refuse any higher version.
OXO_TEST(StateEditorZoomRoundTrip) {
    const vst3::PluginState in = Sample();
    const std::vector<uint8_t> blob = vst3::EncodeState(in);
    OXO_EXPECT_EQ(int(blob[4]), 4);
    vst3::PluginState out;
    OXO_EXPECT(vst3::DecodeState(blob.data(), blob.size(), out));
    OXO_EXPECT_EQ(int(out.editorZoom), 15000);
    OXO_EXPECT(out.otherSession.empty());
    OXO_EXPECT_EQ(out.volume, 42);
    OXO_EXPECT(out.program.bank == "Factory" && out.program.slot == 3);
    OXO_EXPECT(out.theme == in.theme);
    OXO_EXPECT(out.patch.name == "Zoom test");
    OXO_EXPECT(s2::WriteSy1(out.patch) == s2::WriteSy1(in.patch));
}

// What 1.1.9 does with it: ParseSy1 of the text after the v4 header gives
// the same patch (session lines are skipped by every .sy1 reader).
OXO_TEST(StateReadableByOlderVersions) {
    const vst3::PluginState in = Sample();
    const std::vector<uint8_t> blob = vst3::EncodeState(in);
    const std::string_view text = TextOf(blob, in);
    OXO_EXPECT(text.find("\noxo.editorZoom=15000\n") != std::string_view::npos);
    const s2::Sy1Patch old = s2::ParseSy1(text);
    OXO_EXPECT(old.name == "Zoom test");
    OXO_EXPECT(s2::WriteSy1(old) == s2::WriteSy1(in.patch));
}

// A 1.1.9 chunk (no session line) restores, zoom = never set.
OXO_TEST(StateWithoutZoom) {
    vst3::PluginState in = Sample();
    in.editorZoom = 0;
    const std::vector<uint8_t> blob = vst3::EncodeState(in);
    OXO_EXPECT(TextOf(blob, in).find("oxo.") == std::string_view::npos);
    vst3::PluginState out;
    out.editorZoom = 777;
    OXO_EXPECT(vst3::DecodeState(blob.data(), blob.size(), out));
    OXO_EXPECT_EQ(int(out.editorZoom), 0);
    OXO_EXPECT(s2::WriteSy1(out.patch) == s2::WriteSy1(in.patch));
}

// A later version's chunk: a higher version number reads as v4, its unknown
// session lines are kept and written back; a patch named like a session
// line stays a name; a malformed zoom line is ignored (the valid one stays).
OXO_TEST(StateFromLaterVersion) {
    vst3::PluginState in = Sample();
    in.patch.name = "oxo.editorZoom=1";
    std::vector<uint8_t> blob = vst3::EncodeState(in);
    const std::string extra = "oxo.future=abc\noxo.editorZoom=12x\n";
    blob.insert(blob.end(), extra.begin(), extra.end());
    blob[4] = 9;
    vst3::PluginState out;
    OXO_EXPECT(vst3::DecodeState(blob.data(), blob.size(), out));
    OXO_EXPECT(out.patch.name == "oxo.editorZoom=1");
    OXO_EXPECT_EQ(int(out.editorZoom), 15000);
    OXO_EXPECT(out.otherSession == "oxo.future=abc\n");
    OXO_EXPECT(s2::WriteSy1(out.patch) == s2::WriteSy1(in.patch));
    out.editorZoom = 8000;
    const std::vector<uint8_t> again = vst3::EncodeState(out);
    vst3::PluginState back;
    OXO_EXPECT(vst3::DecodeState(again.data(), again.size(), back));
    OXO_EXPECT_EQ(int(back.editorZoom), 8000);
    OXO_EXPECT(back.otherSession == "oxo.future=abc\n");
}

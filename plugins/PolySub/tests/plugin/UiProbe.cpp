#include "Screen.h"
using namespace polysub; using namespace polysub::test;
TEST_CASE("probe")
{
    Folders f; Instance i; Screen s(i);
    s->showView(View::Sound); s.settle();
    auto& knob = s.component("a.flt.reso");
    i.setPos("a.flt.reso", .5);
    s.press(s.centre(knob)); s.dragBy(0,-50); s.release();
    CHECK(i.pos("a.flt.reso") == Approx(.75).margin(1e-5));
    CHECK(Screen::focused() == &knob);
    s.key(juce::KeyPress::upKey);
    CHECK(i.pos("a.flt.reso") == Approx(.76).margin(1e-5));
    s.key(juce::KeyPress::tabKey);
    CHECK(Screen::focused() != &knob);
    if (Screen::focused()) UNSCOPED_INFO(Screen::focused()->getTitle());
    CHECK(s.left() == "x");
}

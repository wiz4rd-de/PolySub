#pragma once

// The real editor in a window, operated with mouse and key events as they arrive from the system.

#include "Instance.h"
#include "PluginEditor.h"
#include "ui/Overlays.h"

#include <algorithm>
#include <functional>
#include <map>

namespace polysub::test
{

struct GestureLog final : juce::AudioProcessorListener
{
    explicit GestureLog(juce::AudioProcessor& p) : processor(p) { p.addListener(this); }
    ~GestureLog() override { processor.removeListener(this); }
    void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override { ++changes; }
    void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override {}
    void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, int index) override { ++begins[index]; }
    void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int index) override { ++ends[index]; }
    void clear()
    {
        begins.clear();
        ends.clear();
        changes = 0;
    }
    juce::AudioProcessor& processor;
    std::map<int, int> begins, ends;
    int changes = 0;
};

/** Points are in the 1280 x 800 pixels of the editor. */
class Screen
{
public:
    explicit Screen(Instance& i) : instance(i), editor(std::make_unique<PolySubEditor>(*i.processor))
    {
#if !JUCE_LINUX
        screenLock.enter(); // the tests share one desktop and one keyboard focus
#endif
        editor->addToDesktop(0);
#if JUCE_LINUX
        editor->setTopLeftPosition(0, 0);
#else
        editor->setTopLeftPosition(juce::Desktop::getMousePosition() + juce::Point<int>(4, 4)); // out of the way of the real pointer
#endif
        editor->setVisible(true);
        // The system gives the keyboard to the window some time later.
        for (int tries = 0; tries < 500 && !editor->getPeer()->isFocused(); ++tries)
        {
            editor->toFront(true);
            pump(10);
        }
        pump(50); // the message about it
        CHECK(editor->getPeer()->isFocused());
        settle();
    }

    PolySubEditor& operator*() { return *editor; }
    PolySubEditor* operator->() { return editor.get(); }
    Session& session() { return instance.session(); }

    /** What the timers of the session and the editor do. */
    void settle(double seconds = 0.04)
    {
        pumpPosted(); // messages of windows, text fields and lists
        session().update();
        editor->update(seconds);
        session().update();
        editor->update(0.001);
    }

    // ---- Finding things ----
    static void visit(juce::Component& root, const std::function<void(juce::Component&)>& f)
    {
        for (auto* c : root.getChildren())
        {
            f(*c);
            visit(*c, f);
        }
    }
    std::vector<juce::Component*> allWith(const juce::String& id, bool onlyShowing = true)
    {
        std::vector<juce::Component*> found;
        visit(editor->content(),
              [&](juce::Component& c)
              {
                  if (c.getComponentID() == id && (!onlyShowing || c.isShowing()))
                      found.push_back(&c);
              });
        return found;
    }
    juce::Component& component(const std::string& id)
    {
        const auto found = allWith(id);
        INFO("control " << id);
        REQUIRE(found.size() == 1);
        return *found.front();
    }
    template <typename C>
    C& control(const std::string& id)
    {
        auto* c = dynamic_cast<C*>(&component(id));
        REQUIRE(c != nullptr);
        return *c;
    }
    /** The front one of all buttons, fields and chips with this accessible name. */
    juce::Component& named(const juce::String& name)
    {
        juce::Component* found = nullptr;
        auto& root = popup() != nullptr ? static_cast<juce::Component&>(*popup()) : editor->content();
        visit(root,
              [&](juce::Component& c)
              {
                  if (c.getTitle() == name && c.isShowing() && dynamic_cast<Caption*>(&c) == nullptr)
                      found = &c;
              });
        INFO("component " << name);
        REQUIRE(found != nullptr);
        return *found;
    }
    template <typename C>
    std::vector<C*> all()
    {
        std::vector<C*> found;
        visit(editor->content(),
              [&](juce::Component& c)
              {
                  if (auto* match = dynamic_cast<C*>(&c); match != nullptr && c.isShowing())
                      found.push_back(match);
              });
        return found;
    }
    bool hasText(const juce::String& text)
    {
        const auto captions = all<Caption>();
        return std::any_of(captions.begin(), captions.end(), [&](const Caption* c) { return c->text() == text; });
    }
    Overlay* popup() { return editor->context().top(); }
    template <typename C>
    C& dialog()
    {
        auto* d = dynamic_cast<C*>(popup());
        REQUIRE(d != nullptr);
        return *d;
    }
    juce::Rectangle<int> areaOf(juce::Component& c) { return editor->content().getLocalArea(&c, c.getLocalBounds()); }
    juce::String left() { return editor->statusLine().leftText(); }
    juce::String right() { return editor->statusLine().rightText(); }

    // ---- Mouse ----
    juce::Point<float> centre(juce::Component& c) { return editor->content().getLocalPoint(&c, c.getLocalBounds().toFloat().getCentre()); }
    void mouse(juce::Point<float> p, juce::ModifierKeys mods)
    {
        time += 10;
        pointer = p;
        juce::ModifierKeys::currentModifiers = mods; // JUCE takes Shift, Ctrl and Alt from here
        if (hasOwnScreen())
            editor->getPeer()->handleMouseEvent(juce::MouseInputSource::InputSourceType::mouse, onScreen(p), mods, 0.0f, 0.0f, time);
        else
            pass(p, mods);
    }
    void moveTo(juce::Point<float> p)
    {
        mouse(p, {});
        settle();
    }
    void press(juce::Point<float> p, int modifiers = 0)
    {
        time += 2000; // never a double click by accident
        mouse(p, juce::ModifierKeys(modifiers));
        mouse(p, juce::ModifierKeys(modifiers | juce::ModifierKeys::leftButtonModifier));
    }
    void dragTo(juce::Point<float> p, int modifiers = 0)
    {
        constexpr int steps = 8;
        const auto start = pointer;
        for (int i = 1; i <= steps; ++i)
            mouse(start + (p - start) * (static_cast<float>(i) / static_cast<float>(steps)), juce::ModifierKeys(modifiers | juce::ModifierKeys::leftButtonModifier));
        settle();
    }
    void dragBy(float dx, float dy, int modifiers = 0) { dragTo(pointer + juce::Point<float>(dx, dy), modifiers); }
    void release(int modifiers = 0)
    {
        mouse(pointer, juce::ModifierKeys(modifiers));
        settle();
    }
    void click(juce::Point<float> p)
    {
        press(p);
        release();
    }
    void click(juce::Component& c) { click(centre(c)); }
    void click(const juce::String& name) { click(named(name)); }
    void rightClick(juce::Component& c) { rightClick(centre(c)); }
    void rightClick(juce::Point<float> p)
    {
        time += 2000;
        mouse(p, {});
        mouse(p, juce::ModifierKeys(juce::ModifierKeys::rightButtonModifier));
        release();
    }
    void doubleClick(juce::Component& c)
    {
        press(centre(c));
        mouse(pointer, {});
        mouse(pointer, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier));
        release();
    }
    void wheel(juce::Component& c, bool up, int modifiers = 0)
    {
        mouse(centre(c), juce::ModifierKeys(modifiers));
        juce::MouseWheelDetails details {};
        details.deltaY = up ? 0.2f : -0.2f;
        // The peer reads the modifier keys of the system, so the event goes to the control itself.
        const auto p = c.getLocalBounds().getCentre().toFloat();
        const auto now = juce::Time::getCurrentTime();
        c.mouseWheelMove(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys(modifiers), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                          &c, &c, now, p, now, 1, false),
                         details);
        settle();
    }

    // ---- Keys ----
    bool key(const juce::KeyPress& k)
    {
        const bool used = editor->getPeer()->handleKeyPress(k);
        pump(5); // text fields answer Enter and Escape with a message
        settle();
        return used;
    }
    bool key(int code, int modifiers = 0) { return key(juce::KeyPress(code, juce::ModifierKeys(modifiers), 0)); }
    void type(const juce::String& text)
    {
        for (const auto c : text)
            key(juce::KeyPress(static_cast<int>(c), {}, c));
    }
    static juce::Component* focused() { return juce::Component::getCurrentlyFocusedComponent(); }
    void focus(juce::Component& c)
    {
        c.grabKeyboardFocus();
        settle();
        REQUIRE(c.hasKeyboardFocus(true));
    }
    /** Picks an entry of the open list. */
    void pick(const juce::String& text)
    {
        auto& menu = dialog<MenuList>();
        const auto& items = menu.items();
        for (size_t i = 0; i < items.size(); ++i)
            if (items[i].text == text)
            {
                click(menu.itemComponent(static_cast<int>(i)));
                return;
            }
        FAIL("no entry " << text);
    }
    bool menuHas(const juce::String& text)
    {
        const auto& items = dialog<MenuList>().items();
        return std::any_of(items.begin(), items.end(), [&](const MenuItem& i) { return i.text == text; });
    }

#if !JUCE_LINUX
    juce::InterProcessLock screenLock { "polysub-interface-tests" };
#endif
    Instance& instance;
    std::unique_ptr<PolySubEditor> editor;
    juce::Point<float> pointer;
    juce::int64 time = 1'000'000;

private:
    /** On Linux every test has a screen of its own, and mouse events take the way of real ones. On macOS and
        Windows the system decides which window a point belongs to, and a desktop that is smaller than the
        editor or shows another window in front would swallow them. */
    static bool hasOwnScreen()
    {
#if JUCE_LINUX
        static const bool own = juce::SystemStats::getEnvironmentVariable("POLYSUB_TEST_PASS_EVENTS", {}).isEmpty();
        return own;
#else
        return false;
#endif
    }

    /** Passes a mouse event to the component under the pointer, as juce::MouseInputSource does. */
    void pass(juce::Point<float> p, juce::ModifierKeys mods)
    {
        using Handler = void (juce::Component::*)(const juce::MouseEvent&);
        const auto now = juce::Time(time);
        const auto send = [&](juce::Component* c, Handler handler, int numClicks)
        {
            if (c == nullptr)
                return;
            const auto at = c->getLocalPoint(&editor->content(), p);
            const juce::MouseEvent e(juce::Desktop::getInstance().getMainMouseSource(), at, mods.withFlags(buttons), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, c, c,
                                     now, c->getLocalPoint(&editor->content(), pressedAt), juce::Time(pressTime), numClicks, wasDragged);
            const juce::Component::SafePointer<juce::Component> safe(c);
            (c->*handler)(e);
            if (safe != nullptr && c != editor.get()) // the editor listens to all its components
                (static_cast<juce::Component&>(*editor).*handler)(e.getEventRelativeTo(editor.get()));
        };
        const int newButtons = mods.getRawFlags() & juce::ModifierKeys::allMouseButtonModifiers;
        if (buttons == 0)
        {
            auto* target = editor->getComponentAt(onScreen(p));
            if (target != under)
            {
                send(under, &juce::Component::mouseExit, 0);
                under = target;
                send(under, &juce::Component::mouseEnter, 0);
            }
        }
        if (newButtons != 0 && buttons == 0)
        {
            clicks = under == pressed && time - pressTime < 400 && p.getDistanceFrom(pressedAt) < 4 ? clicks + 1 : 1;
            buttons = newButtons;
            pressed = under;
            pressTime = time;
            pressedAt = p;
            wasDragged = false;
            if (pressed != nullptr && pressed->getMouseClickGrabsKeyboardFocus())
                pressed->grabKeyboardFocus();
            send(pressed, &juce::Component::mouseDown, clicks);
        }
        else if (newButtons != 0)
        {
            wasDragged = wasDragged || p.getDistanceFrom(pressedAt) >= 4;
            send(pressed, &juce::Component::mouseDrag, clicks);
        }
        else if (buttons != 0)
        {
            send(pressed, &juce::Component::mouseUp, clicks);
            if (clicks == 2)
                send(pressed, &juce::Component::mouseDoubleClick, clicks);
            buttons = 0;
        }
        else
            send(under, &juce::Component::mouseMove, 0);
    }

    juce::Component::SafePointer<juce::Component> under, pressed;
    juce::Point<float> pressedAt;
    juce::int64 pressTime = 0;
    int buttons = 0, clicks = 0;
    bool wasDragged = false;

    juce::Point<float> onScreen(juce::Point<float> p) const { return editor->getLocalPoint(&editor->content(), p); }
};

} // namespace polysub::test

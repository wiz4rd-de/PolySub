#pragma once

// Values as text and back (R-U2, R-U4). Used by the status line, "Enter value…", the host's parameter
// texts and the Matrix view.

#include "Params.h"

#include <optional>
#include <string>
#include <string_view>

namespace polysub
{

/** Positions of all parameters: a value text can depend on a style, a curve or an effect type. */
class PositionSource
{
public:
    virtual ~PositionSource() = default;
    virtual double position(int index) const = 0;

    double value(int index) const { return paramInfo(index).valueAt(position(index)); }
    int choice(int index) const { return paramInfo(index).indexAt(position(index)); }
    bool on(int index) const { return choice(index) != 0; }
};

/** The value of parameter `index` at `position`, e.g. "77.5 ms", "+7.00 cents", "LP4". */
std::string valueText(int index, double position, const PositionSource& all);
/** A depth with a curve (R-M3) times `factor`, e.g. "3.00 st". */
std::string depthText(int index, double position, const PositionSource& all, double factor = 1);
/** The position for a text as a player types it; a missing unit means the one that is shown now. */
std::optional<double> parseValue(int index, std::string_view text, const PositionSource& all);

/** Pieces, also used by the drawings and info lines. Three significant digits. */
std::string number3(double v);
std::string timeText(double seconds);
std::string frequencyText(double hz);
std::string centsText(double cents);
std::string signedText(double v, const std::string& unsignedText);
std::string noteText(int note);

/** Effect of a matrix slot with amount position `x` on `destination` at a full source (R-M2). */
std::string slotAmountText(int destination, double amount, int curve);

inline constexpr const char* minusSign = "\xe2\x88\x92";
inline constexpr const char* plusMinus = "\xc2\xb1";
inline constexpr const char* arrow = "\xe2\x86\x92";
inline constexpr const char* middleDot = "\xc2\xb7";

} // namespace polysub

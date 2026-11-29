#pragma once

#include "WaxDSP.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <functional>

// =============================================================================
// 1. Clickable 3D Wax Cylinder Era Icon
// =============================================================================
class CylinderIconButton : public juce::Component
{
public:
    explicit CylinderIconButton(int eraIndexIn)
        : eraIndex(eraIndexIn)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void setSelected(bool shouldBeSelected)
    {
        if (selected != shouldBeSelected)
        {
            selected = shouldBeSelected;
            repaint();
        }
    }

    std::function<void(int)> onSelect;

    void mouseEnter(const juce::MouseEvent &) override
    {
        hovered = true;
        repaint();
    }
    void mouseExit(const juce::MouseEvent &) override
    {
        hovered = false;
        repaint();
    }

    void mouseDown(const juce::MouseEvent &) override
    {
        if (onSelect)
            onSelect(eraIndex);
    }

    void paint(juce::Graphics &g) override
    {
        const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(eraIndex)];
        const auto bounds = getLocalBounds().toFloat().reduced(4.0f);

        // Recessed velvet peg slot behind cylinder
        g.setColour(selected ? juce::Colour(0xff3a2415) : juce::Colour(0xff1c130e));
        g.fillRoundedRectangle(bounds, 8.0f);

        g.setColour(selected ? juce::Colour(0xffdfb058)
                             : (hovered ? juce::Colour(0xff8a6b3e) : juce::Colour(0xff3c2a1d)));
        g.drawRoundedRectangle(bounds, 8.0f, selected ? 2.2f : 1.2f);

        // Lift cylinder slightly on hover or when mounted
        const float liftY = selected ? -4.0f : (hovered ? -3.0f : 0.0f);

        const float cylW = bounds.getWidth() * 0.56f;
        const float cylH = bounds.getHeight() * 0.56f;
        const float cylX = bounds.getCentreX() - cylW * 0.5f;
        const float cylY = bounds.getY() + 14.0f + liftY;

        // Cast shadow inside rack slot
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillEllipse(cylX + 3.0f, cylY + cylH - 5.0f, cylW, 12.0f);

        // 3D Shaded Wax Cylinder Body
        const juce::Colour baseCol(era.cylinderBodyHex);
        const juce::Colour hiCol(era.cylinderHighlightHex);

        juce::ColourGradient bodyGrad(
            baseCol.darker(0.45f), cylX, cylY,
            baseCol.darker(0.55f), cylX + cylW, cylY, false);
        bodyGrad.addColour(0.30, hiCol);
        bodyGrad.addColour(0.55, baseCol);
        bodyGrad.addColour(0.82, baseCol.darker(0.25f));

        juce::Path cylPath;
        cylPath.addRoundedRectangle(cylX, cylY, cylW, cylH, 5.0f);
        g.setGradientFill(bodyGrad);
        g.fillPath(cylPath);

        // Fine horizontal wax grooves
        g.setColour(juce::Colours::black.withAlpha(0.18f));
        for (float gy = cylY + 12.0f; gy < cylY + cylH - 8.0f; gy += 3.5f)
            g.drawHorizontalLine(static_cast<int>(gy), cylX + 2.0f, cylX + cylW - 2.0f);

        // Top wax rim & hollow plaster/cardboard inner core
        g.setColour(hiCol.brighter(0.15f));
        g.fillEllipse(cylX, cylY - 5.0f, cylW, 11.0f);
        g.setColour(juce::Colour(0xffd8cbb4)); // plaster core
        g.fillEllipse(cylX + cylW * 0.22f, cylY - 3.0f, cylW * 0.56f, 7.0f);
        g.setColour(juce::Colour(0xff1a120d)); // hollow center hole
        g.fillEllipse(cylX + cylW * 0.34f, cylY - 1.5f, cylW * 0.32f, 4.0f);

        // Vintage paper label plaque below cylinder
        const auto labelRect = juce::Rectangle<float>(
            bounds.getX() + 6.0f, bounds.getBottom() - 28.0f, bounds.getWidth() - 12.0f, 22.0f);
        g.setColour(selected ? juce::Colour(0xffe8d6b3) : juce::Colour(0xff2b1e16));
        g.fillRoundedRectangle(labelRect, 4.0f);

        g.setColour(selected ? juce::Colour(0xff23140b) : juce::Colour(0xffd2be9c));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText(era.shortName, labelRect, juce::Justification::centred);
    }

private:
    int eraIndex = 0;
    bool selected = false;
    bool hovered = false;
};

// =============================================================================
// 2. Interactive Antique Brass "WAX METER" Gauge (0% - 100%)
// =============================================================================
class BrassWaxMeter : public juce::Component
{
public:
    BrassWaxMeter()
    {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    }

    void setWaxValue(float newPercent)
    {
        waxPercent = juce::jlimit(0.0f, 100.0f, newPercent);
        repaint();
    }

    void setLiveAudioLevel(float level01)
    {
        liveLevel = juce::jlimit(0.0f, 1.0f, level01);
        repaint();
    }

    std::function<void()> onGestureBegin;
    std::function<void(float)> onValueChanged;
    std::function<void()> onGestureEnd;

    void mouseDown(const juce::MouseEvent &e) override
    {
        dragStartY = e.position.y;
        dragStartValue = waxPercent;
        if (onGestureBegin)
            onGestureBegin();
    }

    void mouseDrag(const juce::MouseEvent &e) override
    {
        const float deltaY = dragStartY - e.position.y;
        const float sensitivity = e.mods.isShiftDown() ? 0.25f : 0.72f;
        const float nextVal = juce::jlimit(0.0f, 100.0f, dragStartValue + deltaY * sensitivity);
        waxPercent = nextVal;
        if (onValueChanged)
            onValueChanged(nextVal);
        repaint();
    }

    void mouseUp(const juce::MouseEvent &) override
    {
        if (onGestureEnd)
            onGestureEnd();
    }

    void mouseDoubleClick(const juce::MouseEvent &) override
    {
        if (onGestureBegin)
            onGestureBegin();
        waxPercent = 68.0f;
        if (onValueChanged)
            onValueChanged(waxPercent);
        if (onGestureEnd)
            onGestureEnd();
        repaint();
    }

    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &wheel) override
    {
        if (onGestureBegin)
            onGestureBegin();
        waxPercent = juce::jlimit(0.0f, 100.0f, waxPercent + wheel.deltaY * 18.0f);
        if (onValueChanged)
            onValueChanged(waxPercent);
        if (onGestureEnd)
            onGestureEnd();
        repaint();
    }

    void paint(juce::Graphics &g) override
    {
        const auto area = getLocalBounds().toFloat().reduced(4.0f);

        // Outer antique brass casing
        juce::ColourGradient bezelGrad(
            juce::Colour(0xffe8c77b), area.getTopLeft(),
            juce::Colour(0xff705121), area.getBottomRight(), false);
        g.setGradientFill(bezelGrad);
        g.fillRoundedRectangle(area, 14.0f);

        const auto face = area.reduced(6.0f);

        // Aged parchment meter dial face
        juce::ColourGradient parchment(
            juce::Colour(0xfff4e6c4), face.getCentreX(), face.getY(),
            juce::Colour(0xffd4bc8c), face.getCentreX(), face.getBottom(), false);
        g.setGradientFill(parchment);
        g.fillRoundedRectangle(face, 10.0f);

        g.setColour(juce::Colour(0xff4e3619));
        g.drawRoundedRectangle(face, 10.0f, 1.5f);

        // Gauge geometry
        const float cx = face.getCentreX();
        const float cy = face.getBottom() - 26.0f;
        const float radius = juce::jmin(face.getWidth() * 0.43f, face.getHeight() * 0.66f);
        const float startAngle = -juce::MathConstants<float>::pi * 0.36f;
        const float endAngle = juce::MathConstants<float>::pi * 0.36f;

        // Track arc
        juce::Path trackArc;
        trackArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour(juce::Colour(0xff8c7349).withAlpha(0.45f));
        g.strokePath(trackArc, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active molten wax fill arc
        const float norm = waxPercent / 100.0f;
        const float activeAngle = startAngle + norm * (endAngle - startAngle);
        juce::Path fillArc;
        fillArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, activeAngle, true);
        g.setColour(juce::Colour(0xffb84a18).interpolatedWith(juce::Colour(0xffd97b1e), 1.0f - norm));
        g.strokePath(fillArc, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Tick marks
        for (int i = 0; i <= 10; ++i)
        {
            const float frac = static_cast<float>(i) / 10.0f;
            const float a = startAngle + frac * (endAngle - startAngle);
            const float rInner = radius - ((i % 2 == 0) ? 13.0f : 9.0f);
            const float rOuter = radius - 3.0f;
            const float sinA = std::sin(a);
            const float cosA = -std::cos(a);

            g.setColour(i >= 8 ? juce::Colour(0xff9c2419) : juce::Colour(0xff3a2613));
            g.drawLine(cx + sinA * rInner, cy + cosA * rInner,
                       cx + sinA * rOuter, cy + cosA * rOuter,
                       (i % 2 == 0) ? 1.8f : 1.0f);
        }

        // Title & vintage readout
        g.setColour(juce::Colour(0xff382411));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("WAX METER", face.withTrimmedTop(8.0f).withHeight(18.0f), juce::Justification::centred);

        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.setColour(juce::Colour(0xff6c4e29));
        g.drawText("CLEAN", face.getX() + 10.0f, face.getBottom() - 48.0f, 44.0f, 14.0f, juce::Justification::centredLeft);
        g.drawText("RUINED", face.getRight() - 56.0f, face.getBottom() - 48.0f, 46.0f, 14.0f, juce::Justification::centredRight);

        // Live trembling needle (subtle mechanical flutter with audio level)
        const float jitter = (liveLevel * 0.055f) * std::sin(static_cast<float>(juce::Time::getMillisecondCounterHiRes() * 0.045));
        const float needleAngle = juce::jlimit(startAngle - 0.04f, endAngle + 0.04f, activeAngle + jitter);
        const float nx = cx + std::sin(needleAngle) * (radius + 2.0f);
        const float ny = cy - std::cos(needleAngle) * (radius + 2.0f);

        g.setColour(juce::Colours::black.withAlpha(0.25f));
        g.drawLine(cx + 2.0f, cy + 2.0f, nx + 2.0f, ny + 2.0f, 2.5f);

        g.setColour(juce::Colour(0xff261b14));
        g.drawLine(cx, cy, nx, ny, 2.4f);

        // Brass pivot cap
        g.setColour(juce::Colour(0xffc99a45));
        g.fillEllipse(cx - 8.0f, cy - 8.0f, 16.0f, 16.0f);
        g.setColour(juce::Colour(0xff4a3214));
        g.drawEllipse(cx - 8.0f, cy - 8.0f, 16.0f, 16.0f, 1.5f);

        // Numeric percentage + drag hint
        g.setColour(juce::Colour(0xff2e1c0d));
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText(juce::String(static_cast<int>(std::round(waxPercent))) + "%",
                   face.withTrimmedTop(face.getHeight() - 22.0f).withHeight(18.0f),
                   juce::Justification::centred);
    }

private:
    float waxPercent = 68.0f;
    float liveLevel = 0.0f;
    float dragStartY = 0.0f;
    float dragStartValue = 68.0f;
};

// =============================================================================
// 3. Interactive Edison Wax Cylinder Phonograph (Tug Down to Increase Wobble!)
// =============================================================================
class PhonographPlayerComponent : public juce::Component
{
public:
    PhonographPlayerComponent()
    {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }

    void setEraIndex(int idx)
    {
        eraIndex = juce::jlimit(0, 3, idx);
        repaint();
    }
    void setWobblePercent(float pct)
    {
        wobblePercent = juce::jlimit(0.0f, 100.0f, pct);
        repaint();
    }
    void setWaxPercent(float pct) { waxPercent = juce::jlimit(0.0f, 100.0f, pct); }
    void setTelemetry(float level01, float mandrelPhaseRad)
    {
        liveLevel = level01;
        mandrelPhase = mandrelPhaseRad;
        repaint();
    }

    std::function<void()> onWobbleGestureBegin;
    std::function<void(float)> onWobbleChanged;
    std::function<void()> onWobbleGestureEnd;
    std::function<void(float)> onTugStressChanged;

    void mouseEnter(const juce::MouseEvent &) override
    {
        hovered = true;
        repaint();
    }
    void mouseExit(const juce::MouseEvent &) override
    {
        hovered = false;
        repaint();
    }

    void mouseDown(const juce::MouseEvent &e) override
    {
        dragging = true;
        dragStartY = e.position.y;
        dragStartWobble = wobblePercent;
        extraTugOffsetPx = 0.0f;

        if (onWobbleGestureBegin)
            onWobbleGestureBegin();
        repaint();
    }

    void mouseDrag(const juce::MouseEvent &e) override
    {
        // Dragging DOWNWARD pulls the phonograph down and increases Wobble!
        const float deltaY = e.position.y - dragStartY;
        const float nextWobble = juce::jlimit(0.0f, 100.0f, dragStartWobble + deltaY * 0.78f);
        wobblePercent = nextWobble;

        // Extra elastic downward pull & flywheel pitch drag while actively tugging down
        extraTugOffsetPx = juce::jlimit(-6.0f, 16.0f, deltaY * 0.16f);
        const float stress = juce::jlimit(0.0f, 1.0f, deltaY / 85.0f);

        if (onWobbleChanged)
            onWobbleChanged(nextWobble);
        if (onTugStressChanged)
            onTugStressChanged(stress);

        repaint();
    }

    void mouseUp(const juce::MouseEvent &) override
    {
        dragging = false;
        extraTugOffsetPx = 0.0f;

        if (onTugStressChanged)
            onTugStressChanged(0.0f);
        if (onWobbleGestureEnd)
            onWobbleGestureEnd();

        repaint();
    }

    void mouseDoubleClick(const juce::MouseEvent &) override
    {
        if (onWobbleGestureBegin)
            onWobbleGestureBegin();
        wobblePercent = 22.0f;
        if (onWobbleChanged)
            onWobbleChanged(wobblePercent);
        if (onWobbleGestureEnd)
            onWobbleGestureEnd();
        repaint();
    }

    void paint(juce::Graphics &g) override
    {
        const auto area = getLocalBounds().toFloat().reduced(6.0f);
        const auto &era = WaxDSP::getEraProfiles()[static_cast<size_t>(eraIndex)];

        // Recessed showcase chamber background
        juce::ColourGradient chamberGrad(
            juce::Colour(0xff231710), area.getCentreX(), area.getY(),
            juce::Colour(0xff120b07), area.getCentreX(), area.getBottom(), false);
        g.setGradientFill(chamberGrad);
        g.fillRoundedRectangle(area, 12.0f);

        g.setColour(juce::Colour(0xff5c4328));
        g.drawRoundedRectangle(area, 12.0f, 1.5f);

        // Suspension anchor plate at the bottom of the chamber
        const float floorY = area.getBottom() - 16.0f;
        g.setColour(juce::Colour(0xff2d2016));
        g.fillRoundedRectangle(area.getX() + 48.0f, floorY, area.getWidth() - 96.0f, 8.0f, 3.0f);

        // Calculate physical vertical tug offset + wobble tilt
        const float wobbleNorm = wobblePercent / 100.0f;
        const float tugDroopPx = wobbleNorm * 22.0f + extraTugOffsetPx;
        const float liveShakeY = std::sin(mandrelPhase) * (wobbleNorm * 2.8f);
        const float liveTilt = std::sin(mandrelPhase * 0.5f) * (wobbleNorm * 0.032f) + (extraTugOffsetPx * 0.002f);

        // Draw brass suspension springs connecting the base to the bottom anchor plate
        const float baseRestY = area.getBottom() - 62.0f;
        const float baseCurrentY = baseRestY + tugDroopPx + liveShakeY;
        auto drawSpring = [&](float sx)
        {
            juce::Path spring;
            const float topY = baseCurrentY + 26.0f;
            const float botY = floorY + 2.0f;
            const int coils = 5;
            spring.startNewSubPath(sx, topY);
            for (int i = 1; i <= coils; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(coils);
                const float y = topY + t * (botY - topY);
                const float xOff = (i == coils) ? 0.0f : ((i % 2 == 0) ? -7.0f : 7.0f);
                spring.lineTo(sx + xOff, y);
            }
            g.setColour(dragging ? juce::Colour(0xfff0c96e) : juce::Colour(0xffa6803d));
            g.strokePath(spring, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        drawSpring(area.getCentreX() - 95.0f);
        drawSpring(area.getCentreX() + 95.0f);

        // Apply tug translation + wobble tilt around phonograph center
        g.saveState();
        const float pivotX = area.getCentreX();
        const float pivotY = baseCurrentY;
        g.addTransform(juce::AffineTransform::rotation(liveTilt, pivotX, pivotY));

        // -----------------------------------------------------------------
        // A. Brass Morning-Glory Acoustic Horn (behind carriage, flaring right)
        // -----------------------------------------------------------------
        const float hornMountX = pivotX - 24.0f;
        const float hornMountY = baseCurrentY - 64.0f;
        const float bellX = pivotX + 128.0f;
        const float bellY = baseCurrentY - 122.0f;
        const float bellPulse = 1.0f + liveLevel * 0.055f;
        const float bellRx = 26.0f * bellPulse;
        const float bellRy = 54.0f * bellPulse;

        // Brass support crane arm
        g.setColour(juce::Colour(0xff3a2f26));
        g.drawLine(pivotX - 102.0f, baseCurrentY - 16.0f, pivotX - 102.0f, hornMountY - 46.0f, 4.5f);
        g.drawLine(pivotX - 102.0f, hornMountY - 46.0f, pivotX + 36.0f, hornMountY - 58.0f, 3.5f);
        g.setColour(juce::Colour(0xffc99a45));
        g.drawLine(pivotX + 36.0f, hornMountY - 58.0f, pivotX + 36.0f, hornMountY - 26.0f, 2.0f);

        // Flared brass horn body
        juce::Path hornBody;
        hornBody.startNewSubPath(hornMountX, hornMountY - 7.0f);
        hornBody.quadraticTo(pivotX + 46.0f, hornMountY - 26.0f, bellX, bellY - bellRy);
        hornBody.lineTo(bellX, bellY + bellRy);
        hornBody.quadraticTo(pivotX + 54.0f, hornMountY + 12.0f, hornMountX, hornMountY + 7.0f);
        hornBody.closeSubPath();

        juce::ColourGradient hornGrad(
            juce::Colour(0xfff2d27d), pivotX + 40.0f, bellY - bellRy,
            juce::Colour(0xff785119), pivotX + 60.0f, bellY + bellRy, false);
        hornGrad.addColour(0.35, juce::Colour(0xffd4a348));
        hornGrad.addColour(0.68, juce::Colour(0xff9b6f26));
        g.setGradientFill(hornGrad);
        g.fillPath(hornBody);
        g.setColour(juce::Colour(0xff4d3210));
        g.strokePath(hornBody, juce::PathStrokeType(1.6f));

        // Horn bell opening (dark bronze interior)
        juce::ColourGradient bellInner(
            juce::Colour(0xff1c1108), bellX - 4.0f, bellY,
            juce::Colour(0xff78501c), bellX + bellRx, bellY, true);
        g.setGradientFill(bellInner);
        g.fillEllipse(bellX - bellRx, bellY - bellRy, bellRx * 2.0f, bellRy * 2.0f);

        g.setColour(juce::Colour(0xffe8c26b));
        g.drawEllipse(bellX - bellRx, bellY - bellRy, bellRx * 2.0f, bellRy * 2.0f, 3.0f);

        // -----------------------------------------------------------------
        // B. Mahogany Wooden Base & Cast-Iron Phonograph Deck
        // -----------------------------------------------------------------
        const auto woodBase = juce::Rectangle<float>(pivotX - 134.0f, baseCurrentY - 12.0f, 268.0f, 40.0f);
        juce::ColourGradient woodGrad(
            juce::Colour(0xff6e381e), woodBase.getTopLeft(),
            juce::Colour(0xff36180b), woodBase.getBottomLeft(), false);
        g.setGradientFill(woodGrad);
        g.fillRoundedRectangle(woodBase, 6.0f);

        // Molded wooden lip & brass nameplate
        g.setColour(juce::Colour(0xff8a4a2a));
        g.fillRoundedRectangle(woodBase.expanded(6.0f, 0.0f).withHeight(8.0f), 3.0f);
        g.setColour(juce::Colour(0xff261007));
        g.drawRoundedRectangle(woodBase, 6.0f, 1.8f);

        // Brass Edison-style front badge
        const auto plaque = juce::Rectangle<float>(pivotX - 54.0f, baseCurrentY + 2.0f, 108.0f, 18.0f);
        g.setColour(juce::Colour(0xffc99c47));
        g.fillRoundedRectangle(plaque, 3.0f);
        g.setColour(juce::Colour(0xff2a190a));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(era.yearLabel + juce::String(" PHONOGRAPH"), plaque, juce::Justification::centred);

        // Cast-iron top bedplate
        g.setColour(juce::Colour(0xff1a1a1d));
        g.fillRoundedRectangle(pivotX - 118.0f, baseCurrentY - 22.0f, 236.0f, 12.0f, 3.0f);
        g.setColour(juce::Colour(0xffbfa054));
        g.drawHorizontalLine(static_cast<int>(baseCurrentY - 17.0f), pivotX - 110.0f, pivotX + 110.0f);

        // Side wind-up brass crank
        const float crankX = pivotX + 134.0f;
        const float crankY = baseCurrentY + 8.0f;
        g.setColour(juce::Colour(0xffc99a45));
        g.drawLine(crankX, crankY, crankX + 16.0f, crankY, 4.0f);
        g.drawLine(crankX + 16.0f, crankY, crankX + 16.0f, crankY - 22.0f, 4.0f);
        g.setColour(juce::Colour(0xff4a2412));
        g.fillRoundedRectangle(crankX + 12.0f, crankY - 28.0f, 18.0f, 8.0f, 3.0f);

        // -----------------------------------------------------------------
        // C. Tapered Brass Mandrel + Spinning Era-Colored Wax Cylinder
        // -----------------------------------------------------------------
        const float mandrelLeftX = pivotX - 92.0f;
        const float mandrelY = baseCurrentY - 64.0f;
        const float cylW = 112.0f;
        const float cylH = 46.0f;
        const float cylJitterY = std::sin(mandrelPhase) * (wobbleNorm * 2.2f);

        // Left cast-iron drive gear housing + pulley wheel
        g.setColour(juce::Colour(0xff27272c));
        g.fillRoundedRectangle(mandrelLeftX - 24.0f, baseCurrentY - 76.0f, 22.0f, 56.0f, 4.0f);
        g.setColour(juce::Colour(0xffc99a45));
        g.drawEllipse(mandrelLeftX - 20.0f, mandrelY - 14.0f, 14.0f, 28.0f, 2.0f);

        // Right end-gate bracket
        g.setColour(juce::Colour(0xff27272c));
        g.fillRoundedRectangle(mandrelLeftX + cylW + 10.0f, baseCurrentY - 64.0f, 12.0f, 44.0f, 3.0f);

        // Brass mandrel shaft
        g.setColour(juce::Colour(0xffd1a44f));
        g.fillRect(mandrelLeftX - 4.0f, mandrelY - 4.0f + cylJitterY, cylW + 18.0f, 8.0f);

        // Mounted Wax Cylinder (colored to active era!)
        const float cylX = mandrelLeftX + 2.0f;
        const float cylY = mandrelY - cylH * 0.5f + cylJitterY;
        const juce::Colour bodyCol(era.cylinderBodyHex);
        const juce::Colour hiCol(era.cylinderHighlightHex);

        // Moving specular sheen synced to real mandrel rotation
        const float spinOffset = 0.28f + 0.10f * std::sin(mandrelPhase);
        juce::ColourGradient cylGrad(
            bodyCol.darker(0.55f), cylX, cylY,
            bodyCol.darker(0.60f), cylX, cylY + cylH, false);
        cylGrad.addColour(spinOffset, hiCol.brighter(0.12f));
        cylGrad.addColour(0.58, bodyCol);
        cylGrad.addColour(0.85, bodyCol.darker(0.25f));

        g.setGradientFill(cylGrad);
        g.fillRoundedRectangle(cylX, cylY, cylW, cylH, 6.0f);

        // Animated rotating helical grooves across the spinning cylinder
        g.saveState();
        g.reduceClipRegion(juce::Rectangle<int>(
            static_cast<int>(cylX), static_cast<int>(cylY),
            static_cast<int>(cylW), static_cast<int>(cylH)));

        const float phaseShift = (mandrelPhase / juce::MathConstants<float>::twoPi) * 6.0f;
        g.setColour(juce::Colours::black.withAlpha(0.22f));
        for (float gx = cylX - 6.0f + phaseShift; gx < cylX + cylW + 6.0f; gx += 6.0f)
            g.drawLine(gx, cylY, gx + 2.0f, cylY + cylH, 1.0f);

        // Subtle wax seam glint that rolls vertically as the cylinder turns
        const float seamY = cylY + std::fmod(mandrelPhase / juce::MathConstants<float>::twoPi, 1.0f) * cylH;
        g.setColour(hiCol.withAlpha(0.28f));
        g.drawHorizontalLine(static_cast<int>(seamY), cylX + 4.0f, cylX + cylW - 4.0f);
        g.restoreState();

        // Cylinder end rim
        g.setColour(bodyCol.brighter(0.1f));
        g.fillEllipse(cylX + cylW - 6.0f, cylY, 12.0f, cylH);
        g.setColour(juce::Colour(0xffd8cbb4));
        g.fillEllipse(cylX + cylW - 3.0f, cylY + 10.0f, 6.0f, cylH - 20.0f);

        // -----------------------------------------------------------------
        // D. Reproducer Carriage & Sapphire Stylus Riding the Wax
        // -----------------------------------------------------------------
        const float repX = cylX + cylW * 0.48f;
        const float repY = cylY - 8.0f;

        // Brass guide rail across front
        g.setColour(juce::Colour(0xffbfa054));
        g.fillRect(mandrelLeftX - 4.0f, baseCurrentY - 34.0f, cylW + 22.0f, 4.0f);

        // Reproducer diaphragm disc
        g.setColour(juce::Colour(0xffd8aa50));
        g.fillEllipse(repX - 14.0f, repY - 12.0f, 28.0f, 24.0f);
        g.setColour(juce::Colour(0xff4d3412));
        g.drawEllipse(repX - 14.0f, repY - 12.0f, 28.0f, 24.0f, 2.0f);

        // Stylus bar touching cylinder surface
        g.setColour(juce::Colour(0xffebe2cf));
        g.drawLine(repX, repY + 6.0f, repX, cylY + 3.0f, 2.2f);

        g.restoreState();

        // -----------------------------------------------------------------
        // E. Interactive Tug Hint & Wobble Tension Indicator
        // -----------------------------------------------------------------
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.setColour(dragging ? juce::Colour(0xfff4cf78)
                             : (hovered ? juce::Colour(0xffd6b576) : juce::Colour(0xff8a7252)));
        const juce::String hint = dragging
                                      ? ("TUGGING WOBBLE: " + juce::String(static_cast<int>(std::round(wobblePercent))) + "%  (RELEASE TO SPRING BACK)")
                                      : "TUG PHONOGRAPH DOWN TO INCREASE WOBBLE  (DOUBLE-CLICK TO RESET)";
        g.drawText(hint, area.withTrimmedTop(8.0f).withHeight(16.0f), juce::Justification::centred);
    }

private:
    int eraIndex = 1;
    float wobblePercent = 22.0f;
    float waxPercent = 68.0f;
    float liveLevel = 0.0f;
    float mandrelPhase = 0.0f;

    bool hovered = false;
    bool dragging = false;
    float dragStartY = 0.0f;
    float dragStartWobble = 22.0f;
    float extraTugOffsetPx = 0.0f;
};
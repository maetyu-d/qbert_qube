#include "MainComponent.h"

namespace
{
constexpr float cubeHalfWidth = 36.0f;
constexpr float cubeHalfHeight = 14.0f;
constexpr float cubeDepth = 48.0f;
constexpr float previewScale = 0.22f;
constexpr float boardXStep = 168.0f;
constexpr float boardYStep = 128.0f;
constexpr int leftSafeMargin = 42;
constexpr int topSafeMargin = 56;
constexpr float leftHudReserve = 340.0f;
constexpr float rightHudReserve = 260.0f;
constexpr float bottomHudReserve = 96.0f;

juce::Font makeArcadeFont (float size, bool bold = false)
{
    auto options = juce::FontOptions (size).withName (juce::Font::getDefaultMonospacedFontName());
    if (bold)
        options = juce::FontOptions (options.getName(), size, juce::Font::bold);
    return juce::Font (options);
}

juce::Colour colourWithBrightness (juce::Colour c, float factor)
{
    return juce::Colour::fromFloatRGBA (juce::jlimit (0.0f, 1.0f, c.getFloatRed() * factor),
                                        juce::jlimit (0.0f, 1.0f, c.getFloatGreen() * factor),
                                        juce::jlimit (0.0f, 1.0f, c.getFloatBlue() * factor),
                                        c.getFloatAlpha());
}
}

MainComponent::MainComponent()
{
    setOpaque (true);
    setWantsKeyboardFocus (true);
    initialiseLevel();
}

void MainComponent::initialiseLevel()
{
    if (mode == GameMode::qubes)
        initialiseQubesLevel();
    else
        initialiseClassicLevel();
}

void MainComponent::initialiseQubesLevel()
{
    targetOrientation = 1;
    requiredLines = 1;

    for (int row = 0; row < gridSize; ++row)
    {
        for (int column = 0; column < gridSize; ++column)
        {
            auto& cube = cubeAt (row, column);
            cube.row = row;
            cube.column = column;
            cube.orientation = (row + column + 1) % orientationCount;
            cube.targetOrientation = targetOrientation;
            cube.locked = false;
        }
    }

    playerPosition = { 2, 2 };
    moveCount = 0;
    rebuildLocks();
}

void MainComponent::initialiseClassicLevel()
{
    for (int row = 0; row < classicRows; ++row)
    {
        for (int column = 0; column <= row; ++column)
        {
            auto& cube = classicCubeAt (row, column);
            cube.row = row;
            cube.column = column;
            cube.changed = false;
            cube.locked = false;
        }
    }

    playerPosition = { 0, 0 };
    moveCount = 0;
    rebuildClassicProgress();
}

void MainComponent::rebuildLocks()
{
    lockedCount = 0;

    for (auto& cube : cubes)
    {
        cube.locked = cube.orientation == cube.targetOrientation;
        if (cube.locked)
            ++lockedCount;
    }

    completedLines = countCompletedLines();
}

void MainComponent::rebuildClassicProgress()
{
    lockedCount = 0;

    for (auto& cube : classicCubes)
    {
        cube.locked = cube.changed;
        if (cube.locked)
            ++lockedCount;
    }
}

int MainComponent::countCompletedLines() const
{
    int lines = 0;

    for (int row = 0; row < gridSize; ++row)
    {
        bool fullRow = true;

        for (int column = 0; column < gridSize; ++column)
            fullRow = fullRow && cubeAt (row, column).locked;

        if (fullRow)
            ++lines;
    }

    for (int column = 0; column < gridSize; ++column)
    {
        bool fullColumn = true;

        for (int row = 0; row < gridSize; ++row)
            fullColumn = fullColumn && cubeAt (row, column).locked;

        if (fullColumn)
            ++lines;
    }

    return lines;
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);

    drawBoard (g);
    drawTargetPreview (g);
    drawHud (g);
}

void MainComponent::resized()
{
}

void MainComponent::visibilityChanged()
{
    if (isShowing())
        grabKeyboardFocus();
}

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::tabKey)
    {
        mode = (mode == GameMode::qubes ? GameMode::classic : GameMode::qubes);
        initialiseLevel();
        repaint();
        return true;
    }

    if (key == juce::KeyPress::leftKey || key.getTextCharacter() == 'a')
        return movePlayer (JumpDirection::downLeft);

    if (key == juce::KeyPress::rightKey || key.getTextCharacter() == 'd')
        return movePlayer (JumpDirection::upRight);

    if (key == juce::KeyPress::upKey || key.getTextCharacter() == 'w')
        return movePlayer (JumpDirection::upLeft);

    if (key == juce::KeyPress::downKey || key.getTextCharacter() == 's')
        return movePlayer (JumpDirection::downRight);

    if (key.getTextCharacter() == 'r' || key == juce::KeyPress ('r'))
    {
        initialiseLevel();
        repaint();
        return true;
    }

    return false;
}

bool MainComponent::movePlayer (JumpDirection direction)
{
    return mode == GameMode::qubes ? movePlayerQubes (direction)
                                   : movePlayerClassic (direction);
}

bool MainComponent::movePlayerQubes (JumpDirection direction)
{
    auto nextPosition = playerPosition;

    switch (direction)
    {
        case JumpDirection::upLeft:    nextPosition += { -1,  0 }; break;
        case JumpDirection::upRight:   nextPosition += {  0,  1 }; break;
        case JumpDirection::downLeft:  nextPosition += {  0, -1 }; break;
        case JumpDirection::downRight: nextPosition += {  1,  0 }; break;
    }

    if (! juce::isPositiveAndBelow (nextPosition.x, gridSize) || ! juce::isPositiveAndBelow (nextPosition.y, gridSize))
        return false;

    auto& currentCube = cubeAt (playerPosition.x, playerPosition.y);

    if (! currentCube.locked)
        currentCube.orientation = orientationForDirection (direction);

    playerPosition = nextPosition;
    ++moveCount;
    rebuildLocks();
    repaint();
    return true;
}

bool MainComponent::movePlayerClassic (JumpDirection direction)
{
    auto nextPosition = playerPosition;

    switch (direction)
    {
        case JumpDirection::upLeft:    nextPosition += { -1, -1 }; break;
        case JumpDirection::upRight:   nextPosition += { -1,  0 }; break;
        case JumpDirection::downLeft:  nextPosition += {  1,  0 }; break;
        case JumpDirection::downRight: nextPosition += {  1,  1 }; break;
    }

    if (nextPosition.x < 0 || nextPosition.x >= classicRows || nextPosition.y < 0 || nextPosition.y > nextPosition.x)
        return false;

    auto& currentCube = classicCubeAt (playerPosition.x, playerPosition.y);
    currentCube.changed = true;

    playerPosition = nextPosition;
    ++moveCount;
    rebuildClassicProgress();
    repaint();
    return true;
}

float MainComponent::sceneScale() const
{
    const auto area = getLocalBounds().toFloat();
    const float availableWidth = juce::jmax (320.0f, area.getWidth() - leftHudReserve - rightHudReserve);
    const float availableHeight = juce::jmax (260.0f, area.getHeight() - (float) topSafeMargin - bottomHudReserve);

    const float boardWidth = mode == GameMode::qubes
        ? boardXStep * 4.0f + cubeHalfWidth * 2.0f
        : boardXStep * 3.0f + cubeHalfWidth * 2.0f;
    const float boardHeight = mode == GameMode::qubes
        ? boardYStep * 4.0f + cubeDepth + cubeHalfHeight * 2.0f + 96.0f
        : boardYStep * 3.2f + cubeDepth + cubeHalfHeight * 2.0f + 96.0f;

    return juce::jlimit (0.62f, 1.0f, juce::jmin (availableWidth / boardWidth, availableHeight / boardHeight));
}

juce::Point<float> MainComponent::cubeTopCenter (int row, int column) const
{
    const auto area = getLocalBounds().toFloat();
    const float scale = sceneScale();
    const float stepX = boardXStep * scale;
    const float stepY = boardYStep * scale;
    const float originX = leftHudReserve + (area.getWidth() - leftHudReserve - rightHudReserve) * 0.50f;
    const float originY = (float) topSafeMargin + 78.0f * scale;

    return
    {
        originX + (float) (column - row) * (stepX * 0.5f),
        originY + (float) (column + row) * (stepY * 0.5f)
    };
}

juce::Point<float> MainComponent::classicCubeTopCenter (int row, int column) const
{
    const auto area = getLocalBounds().toFloat();
    const float scale = sceneScale();
    const float stepX = boardXStep * scale * 0.5f;
    const float stepY = boardYStep * scale * 0.46f;
    const float originX = leftHudReserve + (area.getWidth() - leftHudReserve - rightHudReserve) * 0.50f;
    const float originY = (float) topSafeMargin + 72.0f * scale;

    return
    {
        originX + ((float) column - (float) row * 0.5f) * stepX,
        originY + (float) row * stepY
    };
}

MainComponent::CubeState& MainComponent::cubeAt (int row, int column)
{
    return cubes[(size_t) row * gridSize + (size_t) column];
}

const MainComponent::CubeState& MainComponent::cubeAt (int row, int column) const
{
    return cubes[(size_t) row * gridSize + (size_t) column];
}

MainComponent::ClassicCubeState& MainComponent::classicCubeAt (int row, int column)
{
    return classicCubes[(size_t) classicRowStart (row) + (size_t) column];
}

const MainComponent::ClassicCubeState& MainComponent::classicCubeAt (int row, int column) const
{
    return classicCubes[(size_t) classicRowStart (row) + (size_t) column];
}

void MainComponent::drawBoard (juce::Graphics& g)
{
    if (mode == GameMode::classic)
    {
        drawClassicBoard (g);
        return;
    }

    for (int row = gridSize - 1; row >= 0; --row)
    {
        for (int column = gridSize - 1; column >= 0; --column)
        {
            const auto& cube = cubeAt (row, column);
            const bool playerHere = playerPosition == juce::Point<int> (row, column);
            drawCube (g, cube, playerHere, false);
        }
    }
}

void MainComponent::drawClassicBoard (juce::Graphics& g)
{
    const auto currentPlayerPosition = playerPosition;

    for (int row = classicRows - 1; row >= 0; --row)
    {
        for (int column = row; column >= 0; --column)
        {
            const auto& cube = classicCubeAt (row, column);
            const bool playerHere = currentPlayerPosition == juce::Point<int> (row, column);

            if (! playerHere)
                drawClassicCube (g, cube, false);
        }
    }

    const auto& playerCube = classicCubeAt (currentPlayerPosition.x, currentPlayerPosition.y);
    drawClassicCube (g, playerCube, true);
}

void MainComponent::drawCube (juce::Graphics& g, const CubeState& cube, bool isPlayerOnCube, bool miniature)
{
    drawCubeAt (g, cubeTopCenter (cube.row, cube.column), cube, isPlayerOnCube, miniature);
}

void MainComponent::drawClassicCube (juce::Graphics& g, const ClassicCubeState& cube, bool isPlayerOnCube)
{
    CubeState renderCube;
    renderCube.orientation = cube.changed ? 2 : 1;
    renderCube.targetOrientation = renderCube.orientation;
    renderCube.locked = false;
    drawCubeAt (g, classicCubeTopCenter (cube.row, cube.column), renderCube, isPlayerOnCube, false, false, true);
}

void MainComponent::drawCubeAt (juce::Graphics& g, juce::Point<float> center, const CubeState& cube, bool isPlayerOnCube, bool miniature,
                                bool showArrow, bool classicPalette) const
{
    const float scale = miniature ? previewScale : sceneScale();
    const float halfWidth = cubeHalfWidth * scale;
    const float halfHeight = cubeHalfHeight * scale;
    const float depth = cubeDepth * scale;
    const auto topBack = juce::Point<float> (center.x, center.y - halfHeight * 2.0f);
    const auto topLeft = juce::Point<float> (center.x - halfWidth, center.y - halfHeight);
    const auto topFront = juce::Point<float> (center.x, center.y);
    const auto topRight = juce::Point<float> (center.x + halfWidth, center.y - halfHeight);
    const auto bottomLeft = juce::Point<float> (topLeft.x, topLeft.y + depth);
    const auto bottomFront = juce::Point<float> (topFront.x, topFront.y + depth);
    const auto bottomRight = juce::Point<float> (topRight.x, topRight.y + depth);

    juce::Path top;
    top.startNewSubPath (topBack);
    top.lineTo (topRight);
    top.lineTo (topFront);
    top.lineTo (topLeft);
    top.closeSubPath();

    juce::Path leftFace;
    leftFace.startNewSubPath (topLeft);
    leftFace.lineTo (topFront);
    leftFace.lineTo (bottomFront);
    leftFace.lineTo (bottomLeft);
    leftFace.closeSubPath();

    juce::Path rightFace;
    rightFace.startNewSubPath (topFront);
    rightFace.lineTo (topRight);
    rightFace.lineTo (bottomRight);
    rightFace.lineTo (bottomFront);
    rightFace.closeSubPath();

    const auto sideBase = classicPalette
        ? (cube.orientation == 2 ? juce::Colour::fromRGB (247, 136, 36)
                                 : juce::Colour::fromRGB (227, 221, 92))
        : (cube.orientation % 2 == 0 ? juce::Colour::fromRGB (138, 110, 255)
                                     : juce::Colour::fromRGB (227, 221, 92));
    const auto leftColour = classicPalette
        ? colourWithBrightness (sideBase, 0.92f)
        : colourWithBrightness (sideBase, cube.orientation % 2 == 0 ? 0.90f : 1.00f);
    const auto rightColour = classicPalette
        ? colourWithBrightness (sideBase, 1.06f)
        : colourWithBrightness (sideBase, cube.orientation % 2 == 0 ? 1.05f : 0.86f);
    const auto topFaceColour = juce::Colour::fromRGB (26, 26, 34);
    const auto edgeColour = cube.locked ? juce::Colours::white : juce::Colour::fromRGB (12, 12, 12);

    if (cube.locked)
    {
        g.setColour (juce::Colours::transparentBlack);
        g.fillPath (top);
        g.fillPath (leftFace);
        g.fillPath (rightFace);
        g.setColour (juce::Colours::white);
        g.strokePath (top, juce::PathStrokeType (miniature ? 1.0f : 2.0f));
        g.strokePath (leftFace, juce::PathStrokeType (miniature ? 1.0f : 2.0f));
        g.strokePath (rightFace, juce::PathStrokeType (miniature ? 1.0f : 2.0f));
    }
    else
    {
        g.setColour (leftColour);
        g.fillPath (leftFace);
        g.setColour (rightColour);
        g.fillPath (rightFace);
        g.setColour (topFaceColour);
        g.fillPath (top);
    }

    g.setColour (edgeColour);
    g.strokePath (top, juce::PathStrokeType (miniature ? 1.0f : 2.0f));
    g.strokePath (leftFace, juce::PathStrokeType (miniature ? 1.0f : 2.0f));
    g.strokePath (rightFace, juce::PathStrokeType (miniature ? 1.0f : 2.0f));

    if (showArrow)
    {
        const auto arrowColour = cube.locked
            ? juce::Colours::white
            : juce::Colour::fromRGB (240, 240, 240);

        const float arrowLength = halfWidth * 0.42f;
        const float arrowWidth = halfHeight * 0.9f;
        juce::Path arrow;
        const auto arrowCenter = juce::Point<float> (center.x, center.y - halfHeight * 1.02f);

        switch (cube.orientation)
        {
            case 0:
                arrow.startNewSubPath (arrowCenter.x - arrowWidth * 0.35f, arrowCenter.y + arrowWidth * 0.20f);
                arrow.lineTo (arrowCenter.x, arrowCenter.y - arrowLength);
                arrow.lineTo (arrowCenter.x + arrowWidth * 0.35f, arrowCenter.y + arrowWidth * 0.20f);
                break;
            case 1:
                arrow.startNewSubPath (arrowCenter.x - arrowLength, arrowCenter.y);
                arrow.lineTo (arrowCenter.x + arrowWidth * 0.05f, arrowCenter.y - arrowWidth * 0.32f);
                arrow.lineTo (arrowCenter.x + arrowWidth * 0.05f, arrowCenter.y - arrowLength * 0.02f);
                arrow.lineTo (arrowCenter.x + arrowLength, arrowCenter.y);
                arrow.lineTo (arrowCenter.x + arrowWidth * 0.05f, arrowCenter.y + arrowLength * 0.02f);
                arrow.lineTo (arrowCenter.x + arrowWidth * 0.05f, arrowCenter.y + arrowWidth * 0.32f);
                break;
            case 2:
                arrow.startNewSubPath (arrowCenter.x - arrowWidth * 0.35f, arrowCenter.y - arrowWidth * 0.20f);
                arrow.lineTo (arrowCenter.x, arrowCenter.y + arrowLength);
                arrow.lineTo (arrowCenter.x + arrowWidth * 0.35f, arrowCenter.y - arrowWidth * 0.20f);
                break;
            case 3:
            default:
                arrow.startNewSubPath (arrowCenter.x + arrowLength, arrowCenter.y);
                arrow.lineTo (arrowCenter.x - arrowWidth * 0.05f, arrowCenter.y - arrowWidth * 0.32f);
                arrow.lineTo (arrowCenter.x - arrowWidth * 0.05f, arrowCenter.y - arrowLength * 0.02f);
                arrow.lineTo (arrowCenter.x - arrowLength, arrowCenter.y);
                arrow.lineTo (arrowCenter.x - arrowWidth * 0.05f, arrowCenter.y + arrowLength * 0.02f);
                arrow.lineTo (arrowCenter.x - arrowWidth * 0.05f, arrowCenter.y + arrowWidth * 0.32f);
                break;
        }

        g.setColour (arrowColour);
        g.strokePath (arrow, juce::PathStrokeType (miniature ? 1.0f : 2.6f,
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }

    if (isPlayerOnCube && ! miniature)
    {
        const juce::Point<float> bodyCenter { center.x, center.y - halfHeight * 1.55f };
        const float playerScale = scale;

        g.setColour (juce::Colour::fromRGB (255, 138, 32));
        g.fillEllipse (juce::Rectangle<float> (bodyCenter.x - 18.0f * playerScale, bodyCenter.y - 24.0f * playerScale,
                                               36.0f * playerScale, 40.0f * playerScale));

        g.setColour (juce::Colour::fromRGB (255, 182, 44));
        g.fillEllipse (juce::Rectangle<float> (bodyCenter.x - 12.0f * playerScale, bodyCenter.y - 42.0f * playerScale,
                                               24.0f * playerScale, 22.0f * playerScale));

        g.setColour (juce::Colours::white);
        g.fillEllipse (bodyCenter.x - 9.0f * playerScale, bodyCenter.y - 36.0f * playerScale, 8.0f * playerScale, 10.0f * playerScale);
        g.fillEllipse (bodyCenter.x + 1.0f * playerScale, bodyCenter.y - 36.0f * playerScale, 8.0f * playerScale, 10.0f * playerScale);

        g.setColour (juce::Colours::black);
        g.fillEllipse (bodyCenter.x - 6.5f * playerScale, bodyCenter.y - 32.0f * playerScale, 3.0f * playerScale, 4.0f * playerScale);
        g.fillEllipse (bodyCenter.x + 3.5f * playerScale, bodyCenter.y - 32.0f * playerScale, 3.0f * playerScale, 4.0f * playerScale);

        g.setColour (juce::Colour::fromRGB (218, 68, 52));
        g.fillRoundedRectangle (bodyCenter.x - 20.0f * playerScale, bodyCenter.y - 56.0f * playerScale,
                                40.0f * playerScale, 7.0f * playerScale, 3.0f * playerScale);
    }
}

void MainComponent::drawTargetPreview (juce::Graphics& g)
{
    const int leftColumnX = leftSafeMargin + 28;

    g.setColour (juce::Colours::white);
    g.setFont (makeArcadeFont (20.0f, true));
    if (mode == GameMode::qubes)
    {
        g.drawText ("TARGET", leftColumnX, topSafeMargin + 8, 160, 24, juce::Justification::topLeft, false);

        CubeState previewCube;
        previewCube.orientation = targetOrientation;
        previewCube.targetOrientation = targetOrientation;
        previewCube.locked = false;

        drawCubeAt (g,
                    { (float) leftColumnX + 86.0f, (float) topSafeMargin + 130.0f },
                    previewCube,
                    false,
                    false,
                    false,
                    false);
    }
    else
    {
        g.drawText ("CHANGE TO", leftColumnX, topSafeMargin + 8, 180, 24, juce::Justification::topLeft, false);

        CubeState beforeCube;
        beforeCube.orientation = 1;
        beforeCube.targetOrientation = 1;
        beforeCube.locked = false;
        drawCubeAt (g, { (float) leftColumnX + 52.0f, (float) topSafeMargin + 126.0f }, beforeCube, false, true, false, true);

        g.drawText ("->", leftColumnX + 88, topSafeMargin + 108, 40, 24, juce::Justification::centred, false);

        CubeState afterCube;
        afterCube.orientation = 2;
        afterCube.targetOrientation = 2;
        afterCube.locked = false;
        drawCubeAt (g, { (float) leftColumnX + 140.0f, (float) topSafeMargin + 126.0f }, afterCube, false, true, false, true);
    }
}

void MainComponent::drawHud (juce::Graphics& g)
{
    const bool completed = completedLines >= requiredLines;
    const int leftColumnX = leftSafeMargin + 28;
    const int rightColumnX = getWidth() - (int) rightHudReserve + 58;

    g.setColour (juce::Colours::white);
    g.setFont (makeArcadeFont (17.0f, true));
    g.drawText ("PLAYER 1", leftColumnX + 152, topSafeMargin + 8, 160, 20, juce::Justification::topLeft, false);
    g.drawText ("LEVEL=1", rightColumnX, topSafeMargin + 118, 140, 20, juce::Justification::topLeft, false);
    g.drawText (mode == GameMode::qubes ? "QUBES" : "CLASSIC", rightColumnX, topSafeMargin + 142, 140, 20, juce::Justification::topLeft, false);

    g.setFont (makeArcadeFont (15.0f, false));
    if (mode == GameMode::qubes)
    {
        g.drawText ("LOCKED " + juce::String (lockedCount) + "/25", rightColumnX, topSafeMargin + 18, 160, 18, juce::Justification::topLeft, false);
        g.drawText ("MOVES " + juce::String (moveCount), rightColumnX, topSafeMargin + 42, 160, 18, juce::Justification::topLeft, false);
        g.drawText ("LINES " + juce::String (completedLines) + "/" + juce::String (requiredLines),
                    rightColumnX, topSafeMargin + 66, 160, 18, juce::Justification::topLeft, false);
    }
    else
    {
        g.drawText ("CHANGED " + juce::String (classicChangedCount()) + "/" + juce::String (classicTargetChanges),
                    rightColumnX, topSafeMargin + 18, 170, 18, juce::Justification::topLeft, false);
        g.drawText ("MOVES " + juce::String (moveCount), rightColumnX, topSafeMargin + 42, 160, 18, juce::Justification::topLeft, false);
        g.drawText ("TAB SWITCH", rightColumnX, topSafeMargin + 66, 160, 18, juce::Justification::topLeft, false);
    }
    g.drawText ("WASD / ARROWS", leftColumnX, getHeight() - 92, 220, 18, juce::Justification::topLeft, false);
    g.drawText ("TAB SWITCH", leftColumnX, getHeight() - 62, 180, 18, juce::Justification::topLeft, false);
    g.drawText ("R RESET", leftColumnX, getHeight() - 32, 180, 18, juce::Justification::topLeft, false);

    if (completed)
    {
        g.setFont (makeArcadeFont (18.0f, true));
        g.drawText ("BONUS", rightColumnX, getHeight() - 118, 120, 18, juce::Justification::topLeft, false);
        g.drawText ("TIME", rightColumnX, getHeight() - 92, 120, 18, juce::Justification::topLeft, false);
        g.drawText ("CLEAR", rightColumnX, getHeight() - 66, 120, 18, juce::Justification::topLeft, false);
    }
}

juce::Colour MainComponent::orientationColour (int orientation) const
{
    switch (orientation % orientationCount)
    {
        case 0:  return juce::Colour::fromRGB (255, 196, 64);
        case 1:  return juce::Colour::fromRGB (255, 114, 92);
        case 2:  return juce::Colour::fromRGB (72, 212, 193);
        case 3:  return juce::Colour::fromRGB (98, 156, 255);
        default: return juce::Colour::fromRGB (220, 220, 220);
    }
}

juce::Path MainComponent::makeTopFace (juce::Point<float> center, float halfWidth, float halfHeight) const
{
    juce::Path path;
    path.startNewSubPath (center.x, center.y - halfHeight);
    path.lineTo (center.x + halfWidth, center.y);
    path.lineTo (center.x, center.y + halfHeight);
    path.lineTo (center.x - halfWidth, center.y);
    path.closeSubPath();
    return path;
}

int MainComponent::orientationForDirection (JumpDirection direction) const
{
    switch (direction)
    {
        case JumpDirection::upLeft:   return 0;
        case JumpDirection::upRight:  return 1;
        case JumpDirection::downRight:return 2;
        case JumpDirection::downLeft: return 3;
        default:                      return 0;
    }
}

int MainComponent::classicRowStart (int row) const
{
    return (row * (row + 1)) / 2;
}

int MainComponent::classicChangedCount() const
{
    int count = 0;

    for (const auto& cube : classicCubes)
        if (cube.changed)
            ++count;

    return count;
}

juce::String MainComponent::directionHelpText() const
{
    return "W/Up = jump up-left    D/Right = jump up-right    A/Left = jump down-left    S/Down = jump down-right";
}

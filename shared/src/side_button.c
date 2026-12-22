#include "../include/side_button.h"

/**
 * @param x1                    X-coordinate of the top-left corner
 * @param y1                    Y-coordinate of the top-left corner
 * @param x2                    X-coordinate of the bottom-right corner
 * @param y2                    Y-coordinate of the bottom-right corner
 * @param x_offset              As the icon is drawn starting from the top-left corner, this parameter allows to horizontally align it
 * @param y_offset              As the icon is drawn starting from the top-left corner, this parameter allows to vertically align it
 * @param border_thickness      The thickness of the button's border
 * @param isSelected            Wheter the button has been selected
 * @param isDefined             Wheter the button's Elliptic Region has already been defined
 * @param hasBorders            Wheter the button has a custom border, if FALSE use the Windows' default border
 * @param hdc                   The HDC structure to draw to
 * @param default_color         The default colour to display if isSelected is false
 * @param highligted_colour     The colour to display if isSelected is true
 * @param border_colour         The colour of the border, if it's set to CLR_INVALID the standard Windows border will be used
 * @param icon                  The loaded icon to display on the button
 * @param region                A pointer to a HRGN structure that defines the clickable area
 */
void drawSideButton(int x1, int y1, int x2, int y2, int x_offset, int y_offset, int border_thickness, boolean isSelected, boolean isDefined, boolean hasBorders, HDC hdc,
                    COLORREF default_colour, COLORREF highligted_colour, COLORREF border_colour, HICON icon, HRGN *region)
{
    COLORREF c = isSelected ? highligted_colour : default_colour;
    SelectObject(hdc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(hdc, c);

    // borders
    HPEN hPen = NULL;
    HPEN hOldPen = NULL;
    if (hasBorders)
    {
        hPen = CreatePen(PS_SOLID, border_thickness, border_colour != CLR_INVALID ? border_colour : RGB(1, 1, 1));
        hOldPen = SelectObject(hdc, hPen);
    }

    Ellipse(hdc, x1, y1, x2, y2);
    if (!isDefined)
        *region = CreateEllipticRgn(x1, y1, x2, y2);

    if (border_colour != CLR_INVALID)
        DeleteObject(hPen);

    if (icon)
        DrawIcon(hdc, x1 + x_offset, y1 + y_offset, icon);

    if (hasBorders)
    {
        SelectObject(hdc, hOldPen);
        DeleteObject(hPen);
    }
}
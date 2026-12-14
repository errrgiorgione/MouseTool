#include <math.h>
#include <windef.h>
#include <stdio.h>
#include "../include/ellipse_points.h"

/**
 * @param xc     X-coordinate of the center
 * @param yc     Y-coordinate of the center
 * @param a      Semi-major axis (half-width)
 * @param b      Semi-minor axis (half-height)
 * @param num_points Total number of points to generate
 * @param points Array where the generated points will be stored
 * @param anticlockwise Wheter start calculating the points anticlockwisely
 * @param offset Which point to calculate first in the ellipse (indicates the index, the code will calculate the degree)
 */
void get_ellipse_points(double xc, double yc, double a, double b, int num_points, POINT points[], BOOLEAN anticlockwise, double offset)
{
    // 2 * PI radians represents a full 360-degree rotation
    double pi = acos(-1.0);
    double step = (2.0 * pi) / num_points;
    offset = offset * step;

    int i;
    for (i = 0; i < num_points; i++)
    {
        double t;
        if (!anticlockwise)
            t = offset + i * step; // Current parametric angle
        else
            t = offset - i * step;
        points[i].x = (LONG)(xc + a * cos(t));
        points[i].y = (LONG)(yc + b * sin(t));
    }
}

int calculateValueFromPercentage(int percentage, BOOLEAN x_axis, int window_width, int window_height)
{
    int temp = x_axis ? window_width * percentage / 100 : window_height * percentage / 100;
    return temp;
}

/**
 * @param ellipse_x_center                      X-coordinate of the center
 * @param ellipse_y_center                      Y-coordinate of the center
 * @param inner_ellipse_half_width              Semi-major axis of the inner ellipse (half-width)
 * @param inner_ellipse_half_height             Semi-minor axis of the inner ellipse (half-height)
 * @param outer_ellipse_half_width              Semi-major axis of the outer ellipse (half-width)
 * @param outer_ellipse_half_height             Semi-minor axis of the outer ellipse (half-height)
 * @param window_width                          Width of the created width
 * @param window_height                         Height of the created height
 * @param ellipse_sides_points                  Final array where to store the points
 * @param inner_ellipse_half_width_percentage   Percentage of the semi-major axis (half-width) of the inner ellipse compared to the width of the window it is drawn in
 * @param inner_ellipse_half_height_percentage  Percentage of the semi-minor axis (half-height) of the inner ellipse compared to the height of the window it is drawn in
 * @param outer_ellipse_half_width_percentage   Percentage of the semi-major axis (half-width) of the outer ellipse compared to the width of the window it is drawn in
 * @param outer_ellipse_half_height_percentage  Percentage of the semi-minor axis (half-height) of the outer ellipse compared to the height of the window it is drawn in
 * @param recess_value_percentage               Percentage of the distance between the last point of the outer ellipse and the first point of the inner ellipse (called recess value) compared to the width of the window it is drawn in
 * @param center_x_offset_percentage            Offset of the ellipse's center point on the x-axis compared to the center of the window it is drawn in
 * @param center_y_offset_percentage            Offset of the ellipse's center point on the y-axis compared to the center of the window it is drawn in
 */
void createEllipseRegions(double *ellipses_x_center, double *ellipses_y_center, double *inner_ellipse_half_width, double *inner_ellipse_half_height,
                          double *outer_ellipse_half_width, double *outer_ellipse_half_height, int window_width, int window_height, POINT ellipse_sides_points[ELLIPSE_SIDES][NUM_POLYGON_POINTS],
                          int inner_ellipse_half_width_percentage, int inner_ellipse_half_height_percentage, int outer_ellipse_half_width_percentage, int outer_ellipse_half_height_percentage,
                          int recess_value_percentage, int center_x_offset_percentage, int center_y_offset_percentage)
{
    // calculate ellipse sizes
    *ellipses_x_center = window_width / 2 + calculateValueFromPercentage(center_x_offset_percentage, TRUE, window_width, window_height);
    *ellipses_y_center = window_height / 2 + calculateValueFromPercentage(center_y_offset_percentage, FALSE, window_width, window_height);
    *inner_ellipse_half_width = calculateValueFromPercentage(inner_ellipse_half_width_percentage, TRUE, window_width, window_height);
    *inner_ellipse_half_height = calculateValueFromPercentage(inner_ellipse_half_height_percentage, FALSE, window_width, window_height);
    *outer_ellipse_half_width = calculateValueFromPercentage(outer_ellipse_half_width_percentage, TRUE, window_width, window_height);
    *outer_ellipse_half_height = calculateValueFromPercentage(outer_ellipse_half_height_percentage, FALSE, window_width, window_height);

    /*
    As the ellipse is calculated using 100 points, it means 25 points rappresents a quarter of the eclipse or one side of the ellipse.
    Normally, the ellipse starts being calculated clockwise from its rightmost point, as this creates problem the get_ellipse_points function
    has an offset parameter which let the user decide where to start calculating (the user specifies the index of the point they need if the
    function were to start at its rightmost point, for example the real starting point of the outer ellipse in this script was located at index 13,
    therefore we specify that and then the code proceeds to calculate the angle and the values needed to calculate from the specified point).

    As the Polygon function draws the points in the given order, the inner ellipse is calculated anticlockwise so that it can be drawn from left to right.

    The bottom side's points are the first to be calculated, the function proceeds clockwisely with the other sides' points.
    */
    const int RECESS_VALUE = calculateValueFromPercentage(recess_value_percentage, TRUE, window_width, window_height);
    int outer_ellipse_points_index = 0;
    int inner_ellipse_points_index = 0;
    POINT outer_ellipse_points[NUM_ELLIPSE_POINTS];
    POINT inner_ellipse_points[NUM_ELLIPSE_POINTS];
    get_ellipse_points(*ellipses_x_center, *ellipses_y_center, *outer_ellipse_half_width, *outer_ellipse_half_height, NUM_ELLIPSE_POINTS, outer_ellipse_points, FALSE, 13);
    get_ellipse_points(*ellipses_x_center, *ellipses_y_center, *inner_ellipse_half_width, *inner_ellipse_half_height, NUM_ELLIPSE_POINTS, inner_ellipse_points, TRUE, 36);

    int side;
    for (side = 1; side <= ELLIPSE_SIDES; side++)
    {
        POINT polygon_points[NUM_POLYGON_POINTS];
        memcpy(polygon_points, &outer_ellipse_points[outer_ellipse_points_index], NUM_ELLIPSE_POINTS_PER_SIDE * sizeof(POINT));
        polygon_points[NUM_ELLIPSE_POINTS_PER_SIDE].x = polygon_points[NUM_ELLIPSE_POINTS_PER_SIDE - 1].x + (side <= 2 ? RECESS_VALUE : -RECESS_VALUE);
        polygon_points[NUM_ELLIPSE_POINTS_PER_SIDE].y = inner_ellipse_points[inner_ellipse_points_index].y; // same height as the inner circle
        memcpy(&polygon_points[NUM_ELLIPSE_POINTS_PER_SIDE + 1], &inner_ellipse_points[inner_ellipse_points_index], NUM_ELLIPSE_POINTS_PER_SIDE * sizeof(POINT));

        memcpy(ellipse_sides_points[side - 1], &polygon_points, NUM_POLYGON_POINTS * sizeof(POINT));

        outer_ellipse_points_index += NUM_ELLIPSE_POINTS_PER_SIDE;
        inner_ellipse_points_index = (NUM_ELLIPSE_POINTS - (side * NUM_ELLIPSE_POINTS_PER_SIDE));
    }
}
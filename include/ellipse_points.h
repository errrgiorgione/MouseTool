#ifndef ELLIPSE_POINTS_H
#define ELLIPSE_POINTS_H

#include <stdio.h>
#include <math.h>
#include <windef.h>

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
void get_ellipse_points(double xc, double yc, double a, double b, int num_points, POINT points[], boolean anticlockwise, double offset)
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

#endif
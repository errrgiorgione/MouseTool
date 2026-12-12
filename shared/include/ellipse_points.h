#ifndef ELLIPSE_POINTS_H
#define ELLIPSE_POINTS_H

#define NUM_ELLIPSE_POINTS 100
#define NUM_ELLIPSE_POINTS_PER_SIDE 25
#define NUM_POLYGON_POINTS (NUM_ELLIPSE_POINTS_PER_SIDE * 2 + 1)
#define ELLIPSE_SIDES 4

void get_ellipse_points(double, double, double, double, int, POINT *, BOOLEAN, double);
void createEllipseRegions(double *, double *, double *, double *, double *, double *, int, int, POINT[ELLIPSE_SIDES][NUM_POLYGON_POINTS], int, int, int, int, int, int, int);
int calculateValueFromPercentage(int, BOOLEAN, int, int);

#endif
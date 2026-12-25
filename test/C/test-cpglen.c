/* giza test program — see COPYING.LESSER in the top-level directory.
 * This library is free software; redistribute under the terms of the
 * GNU Lesser General Public License (LGPL, see COPYING.LESSER for details).
 */

/* Test cpglen (string length) in all units.
   xl is the length of the string if drawn horizontally and yl its length if
   drawn vertically, so both are the same distance on the device. */
#include <cpgplot.h>
#include <math.h>
#include <stdio.h>

static int
check (const char *what, float got, float expected)
{
  if (fabsf (got - expected) <= 0.005f * fabsf (expected))
    return 0;
  fprintf (stderr, "FAIL %s: got %g, expected %g\n", what, got, expected);
  return 1;
}

/* Check the units that depend on the size of the panel, with the page divided
   into panels. The length in world coordinates is checked against the box
   around the text, and then used to find the expected fractions. */
static int
check_panels (const char *text, int nx, int ny)
{
  float x[4], y[4], x1, x2, y1, y2, xworld, yworld, xl, yl;
  int nfail = 0;

  cpgsubp (nx, ny);
  cpgpage ();
  cpgsvp (0.2, 0.7, 0.1, 0.9);
  cpgswin (0., 10., 0., 100.);
  cpgsch (2.);

  cpglen (4, text, &xworld, &yworld);
  cpgqtxt (5., 50., 0., 0., text, x, y);
  nfail += check ("panel world xl", xworld, x[3] - x[0]);
  cpgqtxt (5., 50., 90., 0., text, x, y);
  nfail += check ("panel world yl", yworld, y[3] - y[0]);

  cpglen (5, text, &xl, &yl);
  nfail += check ("panel viewport xl", xl, xworld / 10.);
  nfail += check ("panel viewport yl", yl, yworld / 100.);

  cpgqvp (0, &x1, &x2, &y1, &y2);
  cpglen (0, text, &xl, &yl);
  nfail += check ("panel normalized xl", xl, xworld / 10. * (x2 - x1));
  nfail += check ("panel normalized yl", yl, yworld / 100. * (y2 - y1));

  if (nfail > 0)
    fprintf (stderr, "%d checks failed with %d x %d panels\n", nfail, nx, ny);
  return nfail;
}

int
main (void)
{
  const char *text = "10\\u5\\d Hgy";
  float x[4], y[4], x1, x2, y1, y2, xl, yl, blank;
  float width, height, inches, vpx, vpy, dots;
  int nfail = 0;

  if (cpgopen ("test-cpglen.png/png") <= 0)
    return 1;

  /* use different scales in x and y, and a reversed axis */
  cpgpap (8., 0.5);
  cpgpage ();
  cpgsvp (0.2, 0.7, 0.1, 0.9);
  cpgswin (10., 0., 0., 100.);
  cpgsch (2.);

  cpgqvsz (3, &x1, &x2, &y1, &y2);
  width = x2 - x1;
  height = y2 - y1;
  cpgqvsz (1, &x1, &x2, &y1, &y2);
  inches = x2 - x1;
  cpgqvp (3, &x1, &x2, &y1, &y2);
  vpx = x2 - x1;
  vpy = y2 - y1;

  /* get the true length in dots from the box around horizontal text */
  cpgqtxt (5., 50., 0., 0., text, x, y);
  dots = fabsf (x[3] - x[0]) * vpx / 10.;

  cpglen (0, text, &xl, &yl);
  nfail += check ("normalized xl", xl, dots / width);
  nfail += check ("normalized yl", yl, dots / height);
  cpglen (1, text, &xl, &yl);
  nfail += check ("inches xl", xl, dots * inches / width);
  nfail += check ("inches yl", yl, dots * inches / width);
  cpglen (2, text, &xl, &yl);
  nfail += check ("mm xl", xl, 25.4 * dots * inches / width);
  nfail += check ("mm yl", yl, 25.4 * dots * inches / width);
  cpglen (3, text, &xl, &yl);
  nfail += check ("dots xl", xl, dots);
  nfail += check ("dots yl", yl, dots);
  cpglen (5, text, &xl, &yl);
  nfail += check ("viewport xl", xl, dots / vpx);
  nfail += check ("viewport yl", yl, dots / vpy);
  cpglen (4, text, &xl, &yl);
  nfail += check ("world xl", xl, dots * 10. / vpx);
  nfail += check ("world yl", yl, dots * 100. / vpy);

  /* yl is the length of the box around vertical text */
  cpgqtxt (5., 50., 90., 0., text, x, y);
  nfail += check ("world yl against vertical text", yl, fabsf (y[3] - y[0]));

  /* blanks at the end of the string are part of its length */
  cpglen (4, "Hgy", &x1, &yl);
  cpglen (4, "Hgy  Hgy", &blank, &yl);
  blank -= 2.f * x1;
  cpglen (4, "Hgy  ", &x2, &yl);
  nfail += check ("trailing blanks", x2, x1 + blank);

  nfail += check_panels (text, 1, 1);
  nfail += check_panels (text, 2, 1);
  nfail += check_panels (text, 1, 2);

  cpgend ();
  if (nfail == 0)
    printf ("cpglen test passed\n");
  return nfail > 0;
}

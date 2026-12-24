/* giza - a scientific plotting library built on cairo
 *
 * Copyright (c) 2010      James Wetter and Daniel Price
 * Copyright (c) 2010-2012 Daniel Price
 *
 * This library is free software; and you are welcome to redistribute
 * it under the terms of the GNU Lesser General Public License
 * (LGPL, see COPYING.LESSER file for details) and the provision that
 * this notice remains intact. If you modify this file, please
 * note section 2 of the LGPLv3 states that:
 *
 *  a) The work must carry prominent notices stating that you modified
 *  it, and giving a relevant date.
 *
 * This software is distributed "AS IS", with ABSOLUTELY NO WARRANTY.
 * See the LGPL for specific language governing rights and limitations.
 *
 * The Original code is the giza plotting library.
 *
 * Contributor(s):
 *      James Wetter <wetter.j@gmail.com>
 *      Daniel Price <daniel.price@monash.edu> (main contact)
 */

/* Check that the box returned by giza_qtext encloses the text drawn by
   giza_ptext, including descenders and subscripts, at several angles and
   regardless of the angle of the previous string. The box follows the text,
   so it does not reach the baseline if all of the text is above or below it. */

#include <giza.h>
#include <cairo/cairo.h>
#include <math.h>
#include <stdio.h>

#define SIZE 600
#define TOL  2.0   /* pixels */

static int check_string (const char *text, double angle, double just,
                         double previous_angle, int has_depth);
static int check_reaches_baseline (const char *text, int is_blank);
static int check_marker_drawn (double x, double angle);

int
main (void)
{
  static const struct { const char *text; int has_depth; } strings[] = {
    {"HELLO", 0},
    {"Right Ascension", 1},
    {"gypq", 1},
    {"A\\dgy\\u", 1},
    {"10\\u5\\d", 0},
    {"\\u5\\d", 0},
    {"\"", 0},
    {"-", 0},
    {"\\d.\\u", 1},
  };
  static const double angles[] = {0., 35., 90., 180.};
  static const double justs[] = {0., 0.5, 1.};
  int nstrings = sizeof (strings) / sizeof (strings[0]);
  int i, j, k, m, nfail = 0;

  if (giza_open_device_size_cairo (SIZE, SIZE, GIZA_UNITS_PIXELS) <= 0)
    {
      fprintf (stderr, "Error: could not open cairo device\n");
      return 1;
    }

  for (i = 0; i < nstrings; i++)
    for (j = 0; j < 4; j++)
      for (k = 0; k < 3; k++)
        for (m = 0; m < 4; m++)
          nfail += !check_string (strings[i].text, angles[j], justs[k],
                                  angles[m], strings[i].has_depth);
  /* nothing drawn, and a marker following text that is above the baseline */
  nfail += !check_reaches_baseline ("  ", 1);
  nfail += !check_reaches_baseline ("\"\\m17", 0);

  /* a marker at the start of the text, on both sides of x = 0 */
  for (j = 0; j < 4; j++)
    {
      nfail += !check_marker_drawn (-SIZE / 4., angles[j]);
      nfail += !check_marker_drawn (-3., angles[j]);
      nfail += !check_marker_drawn (SIZE / 4., angles[j]);
    }

  giza_close_device ();

  if (nfail > 0)
    {
      fprintf (stderr, "%d text extent checks failed\n", nfail);
      return 1;
    }
  printf ("Text extent test passed\n");
  return 0;
}

static int
check_string (const char *text, double angle, double just,
              double previous_angle, int has_depth)
{
  double xbox[4], ybox[4];
  double c = cos (angle * M_PI / 180.), s = sin (angle * M_PI / 180.);
  double box_bottom = 1e30, box_top = -1e30, box_left = 1e30, box_right = -1e30;
  double ink_bottom = 1e30, ink_top = -1e30, ink_left = 1e30, ink_right = -1e30;
  double x0 = SIZE / 2., y0 = SIZE / 2.;
  int i, row, col, stride, ok;
  const unsigned char *data;
  cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_A8, SIZE, SIZE);
  cairo_t *cr = cairo_create (surface);

  giza_set_cairo_context (cr);
  giza_set_viewport (0., 1., 0., 1.);
  giza_set_window (0., SIZE, 0., SIZE);
  giza_set_character_height (2.);

  /* leave the device in the state set by a string at another angle */
  giza_ptext (x0, y0, previous_angle, 0., "x");

  /* erase it, so that only the string being tested is seen */
  cairo_save (cr);
  cairo_identity_matrix (cr);
  cairo_reset_clip (cr);
  cairo_set_operator (cr, CAIRO_OPERATOR_CLEAR);
  cairo_paint (cr);
  cairo_restore (cr);

  giza_qtext (x0, y0, angle, just, text, xbox, ybox);
  giza_ptext (x0, y0, angle, just, text);

  /* compare extents along and perpendicular to the baseline */
  for (i = 0; i < 4; i++)
    {
      double along = (xbox[i] - x0) * c + (ybox[i] - y0) * s;
      double up = -(xbox[i] - x0) * s + (ybox[i] - y0) * c;
      box_left = fmin (box_left, along);
      box_right = fmax (box_right, along);
      box_bottom = fmin (box_bottom, up);
      box_top = fmax (box_top, up);
    }

  cairo_surface_flush (surface);
  data = cairo_image_surface_get_data (surface);
  stride = cairo_image_surface_get_stride (surface);
  for (row = 0; row < SIZE; row++)
    for (col = 0; col < SIZE; col++)
      if (data[row * stride + col] > 127)
        {
          double dx = col + 0.5 - x0, dy = SIZE - row - 0.5 - y0;
          double along = dx * c + dy * s, up = -dx * s + dy * c;
          ink_left = fmin (ink_left, along);
          ink_right = fmax (ink_right, along);
          ink_bottom = fmin (ink_bottom, up);
          ink_top = fmax (ink_top, up);
        }

  giza_release_cairo_context ();
  cairo_destroy (cr);
  cairo_surface_destroy (surface);

  /* text must be drawn, lie inside the box, and fit it closely vertically */
  ok = ink_top > ink_bottom
    && ink_left > box_left - TOL && ink_right < box_right + TOL
    && fabs (ink_top - box_top) < TOL && fabs (ink_bottom - box_bottom) < TOL
    && (has_depth ? box_bottom < -TOL : box_bottom > -TOL);

  if (!ok)
    fprintf (stderr, "FAIL '%s' angle %g just %g after angle %g: "
             "box [%.1f,%.1f]x[%.1f,%.1f] text [%.1f,%.1f]x[%.1f,%.1f]\n",
             text, angle, just, previous_angle,
             box_left, box_right, box_bottom, box_top,
             ink_left, ink_right, ink_bottom, ink_top);
  return ok;
}

/* The lower edge of the box is on the baseline if the string is blank, in which
   case the box has no height, or if it has a marker standing on the baseline. */
static int
check_reaches_baseline (const char *text, int is_blank)
{
  double xbox[4], ybox[4];
  int ok;
  cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_A8, SIZE, SIZE);
  cairo_t *cr = cairo_create (surface);

  giza_set_cairo_context (cr);
  giza_set_viewport (0., 1., 0., 1.);
  giza_set_window (0., SIZE, 0., SIZE);
  giza_qtext (SIZE / 2., SIZE / 2., 0., 0., text, xbox, ybox);
  giza_release_cairo_context ();
  cairo_destroy (cr);
  cairo_surface_destroy (surface);

  ok = fabs (ybox[0] - SIZE / 2.) < 1e-6
    && (is_blank ? fabs (ybox[1] - ybox[0]) < 1e-6 : ybox[1] > ybox[0] + TOL);
  if (!ok)
    fprintf (stderr, "FAIL '%s': box bottom %g top %g, baseline %g\n",
             text, ybox[0], ybox[1], SIZE / 2.);
  return ok;
}

/* A marker must be drawn, and move the text after it, wherever the string is
   placed: the whole of the string covers more pixels than its text alone. */
static int
check_marker_drawn (double x, double angle)
{
  static const char *text[] = {"g", "\\m17g"};
  int count[2] = {0, 0};
  int i, row, col, stride;
  const unsigned char *data;

  for (i = 0; i < 2; i++)
    {
      cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_A8, SIZE, SIZE);
      cairo_t *cr = cairo_create (surface);

      giza_set_cairo_context (cr);
      giza_set_viewport (0., 1., 0., 1.);
      giza_set_window (-SIZE / 2., SIZE / 2., -SIZE / 2., SIZE / 2.);
      giza_set_character_height (2.);
      giza_ptext (x, 0., angle, 0., text[i]);

      cairo_surface_flush (surface);
      data = cairo_image_surface_get_data (surface);
      stride = cairo_image_surface_get_stride (surface);
      for (row = 0; row < SIZE; row++)
        for (col = 0; col < SIZE; col++)
          count[i] += data[row * stride + col] > 127;

      giza_release_cairo_context ();
      cairo_destroy (cr);
      cairo_surface_destroy (surface);
    }

  if (count[1] > count[0])
    return 1;
  fprintf (stderr, "FAIL marker at x = %g angle %g is not drawn\n", x, angle);
  return 0;
}

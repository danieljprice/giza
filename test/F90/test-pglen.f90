! giza test program — see COPYING.LESSER in the top-level directory.
! This library is free software; redistribute under the terms of the
! GNU Lesser General Public License (LGPL, see COPYING.LESSER for details).
!
program test_pglen
! Test PGLEN (string length) in all units.
! XL is the length of the string if drawn horizontally and YL its length if
! drawn vertically, so both are the same distance on the device.
 implicit none
 character(len=*), parameter :: text = 'Hgy'
 real    :: xbox(4), ybox(4), x1, x2, y1, y2, xl, yl, blank
 real    :: width, height, inches, vpx, vpy, dots
 integer :: nfail

 nfail = 0
 call pgbeg(0, 'test-pglen.png/png', 1, 1)

 ! use different scales in x and y, and a reversed axis
 call pgpap(8., 0.5)
 call pgpage
 call pgsvp(0.2, 0.7, 0.1, 0.9)
 call pgswin(10., 0., 0., 100.)
 call pgsch(2.)

 call pgqvsz(3, x1, x2, y1, y2)
 width = x2 - x1
 height = y2 - y1
 call pgqvsz(1, x1, x2, y1, y2)
 inches = x2 - x1
 call pgqvp(3, x1, x2, y1, y2)
 vpx = x2 - x1
 vpy = y2 - y1

 ! get the true length in dots from the box around horizontal text
 call pgqtxt(5., 50., 0., 0., text, xbox, ybox)
 dots = abs(xbox(4) - xbox(1))*vpx/10.

 call check_units(0, dots/width, dots/height)
 call check_units(1, dots*inches/width, dots*inches/width)
 call check_units(2, 25.4*dots*inches/width, 25.4*dots*inches/width)
 call check_units(3, dots, dots)
 call check_units(4, dots*10./vpx, dots*100./vpy)
 call check_units(5, dots/vpx, dots/vpy)

 ! blanks at the end of the string are part of its length
 call pglen(4, text, x1, yl)
 call pglen(4, text//'  '//text, blank, yl)
 blank = blank - 2.*x1
 call pglen(4, text//'  ', xl, yl)
 call check('trailing blanks', xl, x1 + blank)

 ! fractions of the viewport and panel, with the page divided into panels
 call pgsubp(2, 1)
 call pgpage
 call pgsvp(0.2, 0.7, 0.1, 0.9)
 call pgswin(0., 10., 0., 100.)
 call pgsch(2.)
 call pglen(4, text, x1, y1)
 call check_units(5, x1/10., y1/100.)
 call check_units(0, 0.5*x1/10., 0.8*y1/100.)

 call pgend
 if (nfail > 0) stop 1
 write(*,*) 'PGLEN test passed'

contains

 subroutine check_units(units, xexpected, yexpected)
  integer, intent(in) :: units
  real,    intent(in) :: xexpected, yexpected
  character(len=8) :: label

  call pglen(units, text, xl, yl)
  write(label,'(a,i1)') 'units ', units
  call check(trim(label)//' xl', xl, xexpected)
  call check(trim(label)//' yl', yl, yexpected)
 end subroutine check_units

 subroutine check(what, got, expected)
  character(len=*), intent(in) :: what
  real,             intent(in) :: got, expected

  if (abs(got - expected) > 0.005*abs(expected)) then
     write(*,*) 'FAIL ', what, ': got ', got, ' expected ', expected
     nfail = nfail + 1
  endif
 end subroutine check

end program test_pglen


# ============================================================
# CPE2300 - Lunar Lander
# Team: Argonauts
#
# MustyV Graphics Renderer
# Resolution: 128 x 96
#
# Palette:
#   0 = Black
#   1 = White
#   2 = Light Gray
#   3 = Green
# ============================================================

.equ FB,      0x20000000
.equ PAL,     0x21000000
.equ PRESENT, 0x21001008
.equ W,       128
.equ H,       96

.data
palette:
    .word 0x000000
    .word 0xFFFFFF
    .word 0xD3D3D3
    .word 0x00FF00

.text
main:

    # --------------------------------------------------------
    # Initialize palette
    # --------------------------------------------------------

    la   a0, palette
    li   a1, 4
    li   a2, 0
    call setPalette

    # --------------------------------------------------------
    # Clear background
    # --------------------------------------------------------

    li   a0, 0
    li   a1, 0
    li   a2, W
    li   a3, H
    li   a4, 0
    call fillRect

    # --------------------------------------------------------
    # Stars
    # --------------------------------------------------------

    li   a0, 12
    li   a1, 13
    li   a2, 2
    li   a3, 2
    li   a4, 1
    call fillRect

    li   a0, 32
    li   a1, 24
    li   a2, 2
    li   a3, 2
    li   a4, 1
    call fillRect

    li   a0, 58
    li   a1, 31
    li   a2, 2
    li   a3, 2
    li   a4, 1
    call fillRect

    li   a0, 89
    li   a1, 18
    li   a2, 2
    li   a3, 2
    li   a4, 1
    call fillRect

    li   a0, 108
    li   a1, 33
    li   a2, 2
    li   a3, 2
    li   a4, 1
    call fillRect

    li   a0, 76
    li   a1, 48
    li   a2, 2
    li   a3, 2
    li   a4, 1
    call fillRect

    # --------------------------------------------------------
    # Terrain
    # Five connected sloped segments
    # --------------------------------------------------------

    # Segment 1
    li   a0, 0
    li   a1, 77
    li   a2, 26
    li   a3, 72
    li   a4, 2
    call drawLine

    # Segment 2
    li   a0, 26
    li   a1, 72
    li   a2, 51
    li   a3, 78
    li   a4, 2
    call drawLine

    # Segment 3
    li   a0, 51
    li   a1, 78
    li   a2, 77
    li   a3, 75
    li   a4, 2
    call drawLine

    # Segment 4
    li   a0, 77
    li   a1, 75
    li   a2, 102
    li   a3, 75
    li   a4, 2
    call drawLine

    # Segment 5
    li   a0, 102
    li   a1, 75
    li   a2, 127
    li   a3, 80
    li   a4, 2
    call drawLine

    # --------------------------------------------------------
    # Landing pad
    # --------------------------------------------------------

    li   a0, 83
    li   a1, 73
    li   a2, 15
    li   a3, 2
    li   a4, 3
    call fillRect

    # Left support
    li   a0, 87
    li   a1, 75
    li   a2, 1
    li   a3, 3
    li   a4, 3
    call fillRect

    # Right support
    li   a0, 94
    li   a1, 75
    li   a2, 1
    li   a3, 3
    li   a4, 3
    call fillRect

    # --------------------------------------------------------
    # Rocket
    # Static upright version
    # --------------------------------------------------------

    # Main body
    li   a0, 61
    li   a1, 43
    li   a2, 6
    li   a3, 13
    li   a4, 1
    call fillRect

    # Left leg
    li   a0, 59
    li   a1, 55
    li   a2, 2
    li   a3, 6
    li   a4, 1
    call fillRect

    # Right leg
    li   a0, 67
    li   a1, 55
    li   a2, 2
    li   a3, 6
    li   a4, 1
    call fillRect

    # Left foot
    li   a0, 57
    li   a1, 60
    li   a2, 4
    li   a3, 1
    li   a4, 1
    call fillRect

    # Right foot
    li   a0, 67
    li   a1, 60
    li   a2, 4
    li   a3, 1
    li   a4, 1
    call fillRect

    # --------------------------------------------------------
    # Present framebuffer
    # --------------------------------------------------------

    li   t0, 1
    li   t1, PRESENT
    sw   t0, 0(t1)

halt:
    j halt


# ============================================================
# setPalette
#
# a0 = address of palette data
# a1 = number of colors
# a2 = starting palette index
# ============================================================

setPalette:

    slli t0, a2, 2
    li   t1, PAL
    add  t1, t1, t0

palette_loop:

    beqz a1, palette_done

    lw   t0, 0(a0)
    sw   t0, 0(t1)

    addi a0, a0, 4
    addi t1, t1, 4
    addi a1, a1, -1

    j palette_loop

palette_done:
    ret


# ============================================================
# fillRect
#
# a0 = x
# a1 = y
# a2 = width
# a3 = height
# a4 = color index
# ============================================================

fillRect:

    li   t0, W
    mul  t1, a1, t0
    add  t1, t1, a0

    li   t2, FB
    add  t1, t1, t2

rect_row:

    beqz a3, rect_done

    mv   t3, t1
    mv   t4, a2

rect_pixel:

    beqz t4, rect_next_row

    sb   a4, 0(t3)

    addi t3, t3, 1
    addi t4, t4, -1

    j rect_pixel

rect_next_row:

    add  t1, t1, t0
    addi a3, a3, -1

    j rect_row

rect_done:
    ret


# ============================================================
# drawLine
#
# Bresenham line algorithm
#
# a0 = x0
# a1 = y0
# a2 = x1
# a3 = y1
# a4 = color index
# ============================================================

drawLine:

    # dx = abs(x1 - x0)
    sub  t0, a2, a0
    li   t1, 1

    bge  t0, zero, dx_positive
    neg  t0, t0
    li   t1, -1

dx_positive:

    # dy = -abs(y1 - y0)
    sub  t2, a3, a1
    li   t3, 1

    blt  t2, zero, dy_negative
    neg  t2, t2
    j dy_ready

dy_negative:
    li   t3, -1

dy_ready:

    # error = dx + dy
    add  t4, t0, t2

line_loop:

    # Calculate framebuffer address
    li   t6, W
    mul  t6, a1, t6
    add  t6, t6, a0
    li   t5, FB
    add  t6, t6, t5

    # Draw current pixel
    sb   a4, 0(t6)

    # Stop when endpoint is reached
    beq  a0, a2, check_y
    j calculate_error

check_y:
    beq  a1, a3, line_done

calculate_error:

    # e2 = 2 * error
    slli t5, t4, 1

    # If e2 >= dy:
    blt  t5, t2, skip_x

    add  t4, t4, t2
    add  a0, a0, t1

skip_x:

    # If e2 <= dx:
    bgt  t5, t0, skip_y

    add  t4, t4, t0
    add  a1, a1, t3

skip_y:

    j line_loop

line_done:
    ret

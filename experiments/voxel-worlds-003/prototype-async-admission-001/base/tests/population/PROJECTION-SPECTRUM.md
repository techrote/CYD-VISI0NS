# FLUID projection: convergence depends strongly on spatial scale

**Twenty weighted-Jacobi sweeps leave 96.8383% of the lowest horizontal
mode's initial RMS divergence.** The matched vertical mode retains 94.4485%.
The current solver rapidly damps checkerboards and a random velocity field,
but those results do not establish near-incompressibility at long wavelengths.
This study changes no runtime algorithm, default, allocation or scheduling.

The [JSON receipt](evidence/projection-spectrum.json) and
[CSV measurements](evidence/projection-spectrum.csv) retain all forty cases.
The source is [compare_projection.cpp](compare_projection.cpp).

## Cohort and independent checks

Every case uses a periodic 64×48 staggered grid and restarts from the same
fixture for 1, 5, 10, 20 or 40 sweeps. These are separate projections of fixed
inputs, not an evolving series of FLUID frames. The random fixture uses seed
**0x50524f4a**, xorshift32 and exactly representable FP32 components in [-1,1).
The Fourier fixtures start from the discrete gradient of a cosine potential.

An independent implementation uses double planes, modulo-indexed neighbours,
an algebraically rearranged weighted-Jacobi update and an explicit plane copy
after every sweep. Its final pressure and velocities are compared directly with
the production kernel. The maximum observed velocity error is
**2.0593622e-7**, and the maximum retained-pressure error is **2.7555582e-7**;
both are below the asserted absolute tolerance of 3e-6.

The optimized and ASan/UBSan/float-cast-overflow runs have identical measurements
and hashes for all forty cases. Payload guards, finite outputs, cold/aligned-warm
kinetic-energy nonincrease, and zero-mode preservation pass. Odd sweep counts
1 and 5 independently check that the final pressure is copied back from the
alternating work plane. Local LeakSanitizer is NOT-RUN because the process
tracer prevents it from operating. Physical performance is NOT-RUN.

A standalone build requires only the existing C++ compiler and project source:

~~~sh
g++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off -Iinclude \
  src/population/fluid_kernels.cpp tests/population/compare_projection.cpp \
  -o population_projection
./population_projection --csv projection-spectrum.csv > projection-spectrum.jsonl
~~~

## Why the Fourier result follows from the implemented operators

The backward face-divergence operator D and forward pressure-gradient operator
G compose the same nearest-neighbour Laplacian L = DG:

$$
(Lp)_{x,y}=p_{x-1,y}+p_{x+1,y}+p_{x,y-1}+p_{x,y+1}-4p_{x,y}.
$$

For a periodic mode with wave numbers kx = 2πmx/64 and ky = 2πmy/48,
the positive Laplacian magnitude is

$$
\lambda=4-2\cos(k_x)-2\cos(k_y).
$$

The production weight is ω = 2/3. The error multiplier of one Jacobi sweep is

$$
q=1-\frac{\omega\lambda}{4}
 =1-\frac{4-2\cos(k_x)-2\cos(k_y)}{6}.
$$

If the input velocity is Gφ and the pressure starts at zero, the pressure after
n sweeps is (1−qⁿ)φ. The projected velocity is qⁿGφ. Therefore its RMS-divergence
ratio is |q|ⁿ and its kinetic-energy ratio is q²ⁿ. The test compares these
expectations with the signed velocity response as well as the norms.

The warm fixture starts from pressure 0.375 + 0.25φ. Its residual multiplier is
0.75qⁿ; the constant offset has no gradient. This selected aligned warm start
helps, but a previous frame's pressure is not necessarily aligned with a new
frame's forcing. The study does not assign a universal warm-start gain.

## Measured divergence remaining

Values below are RMS divergence after projection divided by its initial RMS.
The initial pressure is zero except in the explicitly named warm fixture.

| Fixture | 1 sweep | 5 sweeps | 10 sweeps | 20 sweeps | 40 sweeps |
|---|---:|---:|---:|---:|---:|
| Random seeded velocity | 0.334560 | 0.0815975 | 0.0418023 | 0.0207117 | 0.0106156 |
| Checkerboard potential | 0.333333 | 0.00411522 | 0.0000169277 | 0 | 0 |
| Lowest horizontal mode (1,0) | 0.998395 | 0.992000 | 0.984065 | 0.968383 | 0.937766 |
| Lowest vertical mode (0,1) | 0.997148 | 0.985823 | 0.971846 | 0.944485 | 0.892051 |
| Lowest diagonal mode (1,1) | 0.995543 | 0.977914 | 0.956315 | 0.914539 | 0.836381 |
| Lowest horizontal, aligned warm start | 0.748796 | 0.744000 | 0.738048 | 0.726287 | 0.703324 |

The checkerboard has q = −1/3: its signed residual alternates before finite
precision removes it. The FP32 fixture reaches exact zero at 20 sweeps, while
the ideal ratio is approximately 2.87e-10. That exact cancellation applies to
this symmetric fixture; it is not a general zero-divergence guarantee.

The older 0.0539673 random-field ratio was the maximum across different seeded
dimensions in the original qualification. This study's fixed 64×48 random
fixture yields 0.0207117 at twenty sweeps. Both are dominated by a different
spectral mixture from the lowest-mode tests and must not be treated as
worst-case convergence bounds.

## Energy and constant modes

Kinetic energy here is mean((u²+v²)/2), without physical units. At twenty sweeps,
the horizontal, vertical and diagonal potential modes retain respectively
**93.7766%, 89.2051% and 83.6381%** of their initial energy. These values match
the squared signed response. The random fixture retains **50.6021%**: a
divergence-free component should retain motion even under exact projection.

Uniform velocity (u=0.75, v=−0.5) remains bit-exact, with zero divergence and
unchanged energy. Zero velocity and a constant pressure gauge of 0.375 also
remain bit-exact at all five sweep counts. A constant pressure has zero
gradient and is not uniquely determined by this periodic Poisson problem.
The largest observed mean-velocity drift across the nonconstant fixtures is
5.47e-10. Zero initial norm ratios are written as zero by convention; absolute
norms and the fixture identity disambiguate them.

## Consequences and a bounded follow-up

The analytic cold-start sweep counts needed to reach selected lowest-mode
residuals are:

| Mode | At most 50% remains | At most 10% remains | At most 1% remains |
|---|---:|---:|---:|
| Horizontal (1,0) | 432 | 1,434 | 2,867 |
| Vertical (0,1) | 243 | 807 | 1,613 |
| Diagonal (1,1) | 156 | 516 | 1,031 |

These are analytic counts, not measured target costs or recommendations to
raise the production iteration count. Doubling from twenty to forty sweeps
still leaves 93.7766% of the horizontal divergence. More fine-grid sweeps also
mean more work and, for the optional parallel path, more synchronization.

A coarse-grid or multigrid pressure experiment is consequently well motivated.
There is a concrete memory opportunity in the implemented phase reuse: the
second old velocity work plane is dead during projection and becomes the dye
predictor only afterward. Its 3,072 floats could hold three buffers at each of
32×24, 16×12 and 8×6: 3×(768+192+48) = **3,024 floats / 12,096 bytes**, leaving
192 bytes within that existing plane. This is a possible scratch layout, not
an implemented solver or a promised performance gain.

Such an experiment must qualify periodic restriction/prolongation, coarse
operator scaling, constant-pressure gauge handling, the same low-frequency
modes, pressure warm starts and visual changes to the forced fluid trajectory.
The present twenty-sweep solver remains the selected bounded artistic model.

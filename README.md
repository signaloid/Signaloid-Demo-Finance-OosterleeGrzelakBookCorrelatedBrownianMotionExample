[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-dark-latest.png#gh-dark-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-Finance-OosterleeGrzelakBookCorrelatedBrownianMotionExample#gh-dark-mode-only)
[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-light-latest.png#gh-light-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-Finance-OosterleeGrzelakBookCorrelatedBrownianMotionExample#gh-light-mode-only)

# Correlated Brownian Motion from the Oosterlee-Grzelak Book

The product of two correlated Brownian motion paths at maturity, European call and put option payoffs on that product, and its Value at Risk.

## Overview

Modeling the price evolution of a financial instrument in the presence of fluctuating market conditions is a critical task for financial institutions. This application simulates two correlated Brownian motion (CBM) paths, `W1` and `W2`, and computes the distribution of their product `W1 * W2` at maturity. It is adapted to C from the Python code[^1] that accompanies the Oosterlee-Grzelak book[^2].

A Monte Carlo solution of the CBM stochastic differential equation (SDE) typically simulates thousands to hundreds of thousands of paths, each over a number of time steps: 252 steps for the trading days in a year, or a single step for models that permit that simplification. When running on the Signaloid UxHw® acceleration platform, the kernel replaces the samples drawn for each path with a direct computation on a representation of the probability distribution across paths. A single pass over the time steps then gives the same kind of distribution as the Monte Carlo simulation over all of its paths.

### Features

This application calculates:
- **Product of the paths at maturity**: The distribution of `W1 * W2` at the end of a 252-step daily path over one year.
- **European call option payoff**: The payoff `max(W1 * W2 - K, 0)` at maturity, for strike `K`.
- **European put option payoff**: The payoff `max(K - W1 * W2, 0)` at maturity, for strike `K`.
- **Value at Risk**: The `--quantile` quantile (default 0.05) of the change `W1 * W2 - W0 * W0` of the product from its initial value.

## Getting started

### Cloning the repository

The correct way to clone this repository to get the submodules is:
```sh
git clone --recursive git@github.com:signaloid/Signaloid-Demo-Finance-OosterleeGrzelakBookCorrelatedBrownianMotionExample.git
```

If you forgot to clone with `--recursive` and end up with empty submodule directories, you can remedy this with:
```sh
git submodule update --init
```

## Running on Signaloid Cloud Developer Platform

To run this application on the [Signaloid Cloud Developer Platform](https://signaloid.io), you need a Signaloid account. You can sign up using [this link](https://get.signaloid.io).

Once you have an account, click the "add to signaloid.io" button at the top of this README to connect this repository to the platform and run the application.

### Choosing a core

The default core, a Mercury core, gives correct results for every output. The results below were checked against a native Monte Carlo reference with 1,000,000 samples and against the closed-form values in [Expected results](#expected-results):

| Core type | Dependency tracking | Outputs it supports |
|---|---|---|
| Mercury | Advanced | All. The default. |
| Rome | None | None. |
| Rome | Basic | None. |
| Athens | None | None. |
| Athens | Basic | None. |
| Europa, Jupiter | | Not evaluated. |

Every output depends on the correlation between the two paths, which share the same white noise through the correlated increments. A Mercury core tracks that correlation: at precision 32, its mean of the product is within 0.1 percent of the closed-form value, its call and put prices are within about 0.6 percent of the Monte Carlo reference, and its Value at Risk is within about 1 percent. Rome and Athens cores lose the correlation between `W1` and `W2`. With no dependency tracking, the mean of the product comes out as `W0 * W0` (25 instead of 24.1) and its variance about six times too large. With basic dependency tracking, both are further off. The option payoffs and the Value at Risk inherit these errors, so use a Mercury core for all outputs.

## Running locally

You can compile and run this application locally as a native Monte Carlo implementation, using the GNU Scientific Library (GSL)[^3] to generate samples.

### Prerequisites

The native build needs GNU Make, a C compiler, and GSL.

On Linux (Debian/Ubuntu):
```bash
sudo apt-get install -y build-essential libgsl-dev
```

On macOS, install the Xcode Command Line Tools and then install GSL with [Homebrew](https://brew.sh):
```bash
xcode-select --install
brew install gsl
```

The top-level `Makefile` detects the GSL install location on macOS, covering Homebrew on Apple Silicon (`/opt/homebrew`), Homebrew on Intel (`/usr/local`) and MacPorts (`/opt/local`).

### Compilation

From the repository root:
```bash
make local-build
```

This builds the native Monte Carlo executable `demo-native-mc` at the repository root, against the UxHw compatibility shim in `submodules/compat`. Run `make clean` to remove the build artifacts.

### Execution

Run in Monte Carlo mode with 100,000 iterations for the product of the paths at maturity:
```bash
./demo-native-mc -S 0 -M 100000
```

The results are in `data.out`.
The first line has the execution time in microseconds.
The next lines have the 100,000 output samples.
Monte Carlo mode needs a single output (`-S 0` to `-S 3`).
For the Value at Risk (`-S 3`), a scalar output, `data.out` has the single Value at Risk value.

> **Note:** Without `-M`, the native build evaluates each output once, with a *single sample* from the compatibility layer, so each output is one sample. The distributional result comes from running on the Signaloid platform. Use Monte Carlo mode (`-M N`) for a representative native result.

## Command-line options

| Short | Long | Type | Default | Description |
|-------|------|------|---------|-------------|
| `-S` | `--select-output` | int | 4 | Select an output, 0 to 3, or 4 for all outputs. See [Outputs](#outputs) |
| `-o` | `--output` | string | - | Write the outputs to a CSV file. Not supported with `-M` |
| `-M` | `--multiple-executions` | int | 1 | Number of Monte Carlo iterations (only needed for local execution) |
| `-T` | `--time` | flag | false | Print the execution time of the kernel |
| `-j` | `--json` | flag | false | Print the outputs in JSON format |
| `-h` | `--help` | flag | false | Display the help message |
| | `--frequency`, `--frequency-index` | int | 0 | Time step: 0 for daily (252 steps per year), 1 for monthly (12 steps per year), 2 for yearly (1 step per year) |
| | `--maturity-time`, `--maturity-time-years` | double | 1.0 | Time to maturity, in years |
| | `--initial-value`, `--initial-portfolio-value` | double | 5.0 | Initial value `W0` of both paths |
| | `--rho`, `--correlation` | double | -0.9 | Correlation between the increments of the two paths, in [-1, 1] |
| | `--strike`, `--strike-price` | double | 24.0 | Strike price of the options |
| | `--quantile`, `--quantile-probability` | double | 0.05 | Quantile probability of the Value at Risk |

**Note**: When running on Signaloid's platform, do not set `-M`. The platform's distribution arithmetic gives the output distributions in a single execution.

## Outputs

| `-S` | Output | Type | Description |
|------|--------|------|-------------|
| 0 | Brownian path product at maturity | Distribution | The product `W1 * W2` at maturity, with the time step set by `--frequency` (daily by default). |
| 1 | Call option payoff | Distribution | The European call payoff `max(W1 * W2 - K, 0)` at maturity. |
| 2 | Put option payoff | Distribution | The European put payoff `max(K - W1 * W2, 0)` at maturity. |
| 3 | Value at Risk | Scalar | The `--quantile` quantile of `W1 * W2 - W0 * W0`. A negative value is a loss. |
| 4 | All outputs (default) | | |

Each output simulates its own pair of paths, so with `-S 4` the four outputs come from independent simulations.

## Model

### Correlated paths

The two paths start at the same initial value $W_0$ and follow

$$dW_1 = dB_1, \qquad dW_2 = \rho\, dB_1 + \sqrt{1 - \rho^2}\, dB_2$$

with independent standard Brownian motions $B_1$ and $B_2$, so the increments of $W_1$ and $W_2$ have correlation $\rho$.

### Discrete time steps

The application divides the time to maturity $T$ into $N$ steps of length $\Delta t = T / N$ and advances both paths with

$$W_{1,i+1} = W_{1,i} + \sqrt{\Delta t}\, Z_{1,i}, \qquad W_{2,i+1} = W_{2,i} + \sqrt{\Delta t} \left( \rho Z_{1,i} + \sqrt{1 - \rho^2}\, Z_{2,i} \right)$$

with independent standard normal increments $Z_{1,i}$ and $Z_{2,i}$. The output is the product $P = W_1 W_2$ at maturity. Both paths start at $W_0$, so the product starts at $W_0^2$, 25 by default, just above the default strike price of 24.

### Option payoffs and Value at Risk

The payoffs of a European call and put with strike $K$ on the product are

$$C = \max(P - K, 0), \qquad P_{\text{put}} = \max(K - P, 0)$$

The option price is the mean of each payoff distribution. The distribution itself shows what a mean alone hides: the probability mass at zero, where the option expires out of the money, and the spread of the payoff when it does not.

The Value at Risk is the $q$ quantile of the change $P - W_0^2$, with $q$ set by `--quantile`.

## Implementation details

### One path, two backends

`kernel.c` holds the correlated path, `correlatedBrownianMotionSinglePath()`, written once against the UxHw API, and the `calculateOutputUxHw()` and `calculateOutputMonteCarlo()` entry points that dispatch on the selected output:

- **Distributional** (Signaloid platform, `correlated-brownian-motion-uxhw.c`): `UxHwDoubleGaussDist()` returns the full standard normal distribution, so a single path gives the distribution of the product across all paths. The Value at Risk is `UxHwDoubleQuantile()` of the change in the product.
- **Monte Carlo** (native build, `correlated-brownian-motion-monte-carlo.c`): `UxHwDoubleGaussDist()` returns one sample from the GSL compatibility layer, so the kernel runs the path once per iteration. The Value at Risk is the quantile of the samples.

### Payoffs on a distribution

On a distribution, a plain `fmax()` does not compute `max(x, 0)`. The distributional kernel instead takes the probability $p$ that $x$ is above zero with `UxHwDoubleProbabilityGT()`, restricts $x$ to its positive support with `UxHwDoubleLimitDistributionSupport()`, and mixes the result with a point mass at zero of weight $1 - p$ using `UxHwDoubleMixture()`. When no part of the distribution is above zero, the result is zero. The Monte Carlo kernel uses `fmax()` on each sample.

## Expected results

Native Monte Carlo, 1,000,000 iterations, `GSL_RNG_SEED=7`, default parameters:

| `-S` | Output | Mean | Variance | Closed-form mean | Closed-form variance |
|------|--------|------|----------|------------------|----------------------|
| 0 | Brownian path product at maturity | 24.101 | 6.811 | 24.1 | 6.81 |
| 1 | Call option payoff | 1.072 | 2.261 | | |
| 2 | Put option payoff | 0.971 | 2.470 | | |
| 3 | Value at Risk | -5.22 | | | |

With $X = W_1(T) - W_0$ and $Y = W_2(T) - W_0$ jointly Gaussian with variance $T$ and correlation $\rho$, the product has mean $W_0^2 + \rho T$ and variance $2 W_0^2 T (1 + \rho) + T^2 (1 + \rho^2)$, for any number of time steps. The call and put prices differ by the mean of the product minus the strike, $24.1 - 24 = 0.1$.

## Repository structure

```
.
├── README.md                                    # This file
├── Makefile                                     # Native Monte Carlo build (make local-build)
├── signaloid.yaml                               # Signaloid platform configuration
├── inputs/                                      # No input files; see the README
├── src/
│   ├── main.c                                   # Entry point and output handling
│   ├── kernel.c                                 # Correlated path and per-output dispatch
│   ├── correlated-brownian-motion-uxhw.c        # Distributional payoffs and Value at Risk (one pass)
│   ├── correlated-brownian-motion-monte-carlo.c # Monte Carlo paths, payoffs and Value at Risk
│   ├── utilities.c                              # Command-line parsing
│   └── config.mk                                # Source list for the Signaloid build
└── submodules/
    ├── common/                                  # Command-line parsing and output routines
    └── compat/                                  # UxHw compatibility layer for native builds
```

## References

[^1]: L. A. Grzelak, QuantFinanceBook, Python code for Chapter 9, [`Exe09_14.py`](https://github.com/LechGrzelak/QuantFinanceBook/blob/master/PythonCodes/Chapter%2009/Exe09_14.py).

[^2]: C. W. Oosterlee and L. A. Grzelak, *Mathematical Modeling and Computation in Finance: With Exercises and Python and MATLAB Computer Codes*, World Scientific Publishing, 2019. [Google Books](https://books.google.com/books?id=TsPKDwAAQBAJ)

[^3]: [GNU Scientific Library](https://www.gnu.org/software/gsl/)

## License

See [LICENSE](LICENSE).

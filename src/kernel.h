/*
 *	Copyright (c) 2024-2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

#pragma once

#include <stdlib.h>
typedef enum
{
	kOutputVariableIndexPriceAtBrownianPathEnd  = 0,
	kOutputVariableIndexCallOptionPrice         = 1,
	kOutputVariableIndexPutOptionPrice          = 2,
	kOutputVariableIndexValueAtRisk             = 3,
	kOutputVariableIndexMax,
} OutputVariableIndex;

typedef enum
{
	kCorrelatedBrownianMotionConfigFrequencyIndexDays   = 0,
	kCorrelatedBrownianMotionConfigFrequencyIndexMonths = 1,
	kCorrelatedBrownianMotionConfigFrequencyIndexYears  = 2,
	kCorrelatedBrownianMotionConfigFrequencyIndexMax,
} CorrelatedBrownianMotionConfigFrequencyIndex;

typedef enum
{
	kCorrelatedBrownianMotionConfigFrequencyDays    = 252,
	kCorrelatedBrownianMotionConfigFrequencyMonths  = 12,
	kCorrelatedBrownianMotionConfigFrequencyYears   = 1,
} CorrelatedBrownianMotionConfigFrequency;

/**
 *	@brief	Model parameters consumed by the kernels. The command-line
 *		parser fills these in directly, so the kernels do not depend
 *		on the demo's command-line handling.
 */
typedef struct
{
	unsigned int    frequencyIndex;
	double          maturityTime;
	double          initialPortfolioValue;
	double          correlation;
	double          strikePrice;
	double          quantileProbability;
} KernelParameters;

/**
 *	@brief	Simulate a single pair of correlated Brownian motion paths `W1`
 *		and `W2` from `t = 0` to `t = T` in `numberOfSteps` steps and
 *		return their product `W1 * W2`. The white-noise increments use
 *		`UxHwDoubleGaussDist`: in UxHw mode this returns the full standard
 *		normal distribution, yielding a distributional result; in Monte
 *		Carlo mode it returns a single sample, yielding one Monte Carlo
 *		sample.
 *
 *	@param	numberOfSteps		: Number of time steps to simulate.
 *	@param	maturityTime		: The maturity time `T` of the path.
 *	@param	correlation		: The correlation `rho` between the two Brownian motion increments.
 *	@param	initialPortfolioValue	: The initial value `W0` of both `W1` and `W2` at `t = 0`.
 *	@return	double			: Returns `W1 * W2` at the end of the path.
 */
double
correlatedBrownianMotionSinglePath(
	size_t  numberOfSteps,
	double  maturityTime,
	double  correlation,
	double  initialPortfolioValue);

/**
 *	@brief	UxHw-mode calculation kernel. Computes the selected output(s) using
 *		distributional arithmetic on a single path. Writes per-output
 *		results into `outputVariables` and the single distributional
 *		result into `monteCarloOutputSamples[0]`.
 *
 *	@param	parameters		: The model parameters.
 *	@param	outputSelect		: Which output to compute, or `kOutputVariableIndexMax` for all.
 *	@param	outputVariables		: Array of size `kOutputVariableIndexMax` to fill.
 *	@param	monteCarloOutputSamples	: Single-element array for the distributional result.
 *	@return	double			: Returns the value of the selected output (or the Value at Risk when all outputs are selected).
 */
double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);

/**
 *	@brief	Monte Carlo calculation kernel. Runs
 *		`numberOfMonteCarloIterations` independent paths
 *		into `monteCarloOutputSamples` and computes the selected output
 *		over the sample array using `fmax`-based payoff math (no UxHw
 *		distributional API). Writes per-output results into
 *		`outputVariables`.
 *
 *	@param	parameters			: The model parameters.
 *	@param	outputSelect			: Which output to compute, or `kOutputVariableIndexMax` for all.
 *	@param	numberOfMonteCarloIterations	: Number of independent paths to simulate.
 *	@param	outputVariables			: Array of size `kOutputVariableIndexMax` to fill.
 *	@param	monteCarloOutputSamples		: Array of `numberOfMonteCarloIterations` doubles, filled with samples.
 *	@return	double				: Returns the value of the selected output.
 */
double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);

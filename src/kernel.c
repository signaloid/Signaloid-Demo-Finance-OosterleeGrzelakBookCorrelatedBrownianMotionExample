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

#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#include <uxhw.h>
#include "kernel.h"
#include "correlated-brownian-motion-uxhw.h"
#include "correlated-brownian-motion-monte-carlo.h"

double
correlatedBrownianMotionSinglePath(
	size_t  numberOfSteps,
	double  maturityTime,
	double  correlation,
	double  initialPortfolioValue)
{
	double  dt;
	double  sqrtDt;
	double  oneMinusRhoSquaredRooted;
	double  Z1;
	double  Z2;
	double  W1;
	double  W2;
	double  S1;
	double  S2;

	/*
	 *	Guard against a zero step count, which would otherwise produce a
	 *	non-finite `dt` and propagate inf/NaN through the path.
	 */
	if (numberOfSteps == 0)
	{
		numberOfSteps = 1;
	}

	oneMinusRhoSquaredRooted = sqrt(1.0 - pow(correlation, 2));
	dt      = maturityTime / numberOfSteps;
	sqrtDt  = pow(dt, 0.5);

	S1 = S2 = 0.0;

	for (size_t ii = 0 ; ii < numberOfSteps ; ii++)
	{
		/*
		 *	Standard normal white noise for the two correlated Brownian
		 *	motion increments. The function UxHwDoubleGaussDist() returns
		 *	a `double` that also has associated with it a complete
		 *	probability distribution.
		 */
		Z1  = UxHwDoubleGaussDist(0.0, 1.0);
		Z2  = UxHwDoubleGaussDist(0.0, 1.0);
		S1  = S1 + Z1;
		S2  = S2 + (correlation * Z1 + oneMinusRhoSquaredRooted * Z2);
	}

	W1 = initialPortfolioValue + sqrtDt * S1;
	W2 = initialPortfolioValue + sqrtDt * S2;

	return W1 * W2;
}

/*
 *	Translate the user-selected reporting frequency into a count of simulation
 *	time steps over the given maturity time.
 */
static size_t
numberOfStepsForFrequency(const KernelParameters * parameters)
{
	double  stepsPerYear;
	double  steps;

	if (parameters->frequencyIndex == kCorrelatedBrownianMotionConfigFrequencyIndexDays)
	{
		stepsPerYear = (double) kCorrelatedBrownianMotionConfigFrequencyDays;
	}
	else if (parameters->frequencyIndex == kCorrelatedBrownianMotionConfigFrequencyIndexMonths)
	{
		stepsPerYear = (double) kCorrelatedBrownianMotionConfigFrequencyMonths;
	}
	else
	{
		stepsPerYear = (double) kCorrelatedBrownianMotionConfigFrequencyYears;
	}

	/*
	 *	`maturityTime` is in years and is routinely fractional (the no-OS
	 *	build uses 2/252). Convert to an integer only after multiplying by
	 *	the step frequency, otherwise every sub-year maturity truncates to
	 *	zero steps. Round rather than truncate the product as well: a whole
	 *	number of steps can still land just below the integer in binary
	 *	floating point, so truncation would silently drop a step. For
	 *	example, a 4037-day maturity computes as 4036.9999999999995.
	 */
	steps = round(parameters->maturityTime * stepsPerYear);

	/*
	 *	Written as a negated `>=` so that a NaN maturity time also falls
	 *	through to the single-step floor below.
	 */
	if (!(steps >= 1.0))
	{
		steps = 1.0;
	}

	return (size_t) steps;
}

double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	double  result = 0.0;
	double  stockPriceAtMaturity;
	double  valueAtRisk;
	bool    calculateAllOutputs;
	size_t  numberOfSteps           = numberOfStepsForFrequency(parameters);
	double  maturityTime            = parameters->maturityTime;
	double  correlation             = parameters->correlation;
	double  initialPortfolioValue   = parameters->initialPortfolioValue;

	calculateAllOutputs = (outputSelect == kOutputVariableIndexMax);

	/*
	 *	Each output below re-simulates its own independent correlated
	 *	Brownian motion path, matching the original combined
	 *	implementation. This means, when `calculateAllOutputs` is true,
	 *	the Brownian-path-product, call, put, and Value at Risk outputs are
	 *	each computed from a statistically independent path rather than
	 *	a single shared one.
	 */
	if (calculateAllOutputs || outputSelect == kOutputVariableIndexPriceAtBrownianPathEnd)
	{
		stockPriceAtMaturity        = correlatedBrownianMotionUxHw(numberOfSteps, maturityTime, correlation, initialPortfolioValue);
		monteCarloOutputSamples[0]  = stockPriceAtMaturity;

		result = outputVariables[kOutputVariableIndexPriceAtBrownianPathEnd] = stockPriceAtMaturity;
	}

	if (calculateAllOutputs || outputSelect == kOutputVariableIndexCallOptionPrice)
	{
		double payoff;

		stockPriceAtMaturity        = correlatedBrownianMotionUxHw(numberOfSteps, maturityTime, correlation, initialPortfolioValue);
		payoff                      = callOptionPayoffUxHw(stockPriceAtMaturity, parameters->strikePrice);
		monteCarloOutputSamples[0]  = payoff;

		result = outputVariables[kOutputVariableIndexCallOptionPrice] = payoff;
	}

	if (calculateAllOutputs || outputSelect == kOutputVariableIndexPutOptionPrice)
	{
		double payoff;

		stockPriceAtMaturity        = correlatedBrownianMotionUxHw(numberOfSteps, maturityTime, correlation, initialPortfolioValue);
		payoff                      = putOptionPayoffUxHw(stockPriceAtMaturity, parameters->strikePrice);
		monteCarloOutputSamples[0]  = payoff;

		result = outputVariables[kOutputVariableIndexPutOptionPrice] = payoff;
	}

	if (calculateAllOutputs || outputSelect == kOutputVariableIndexValueAtRisk)
	{
		/*
		 *	The simulated quantity is the product `W1 * W2`, whose
		 *	initial value is `W0 * W0` (both paths start at `W0`). The
		 *	returns are measured against that initial product.
		 */
		stockPriceAtMaturity    = correlatedBrownianMotionUxHw(numberOfSteps, maturityTime, correlation, initialPortfolioValue);
		valueAtRisk             = computeValueAtRiskUxHw(
			stockPriceAtMaturity, parameters->quantileProbability,
			initialPortfolioValue * initialPortfolioValue
		);
		monteCarloOutputSamples[0] = valueAtRisk;

		result = outputVariables[kOutputVariableIndexValueAtRisk] = valueAtRisk;
	}

	return result;
}

double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	double  result = 0.0;
	double  stockPriceAtMaturity;
	double  valueAtRisk;
	bool    calculateAllOutputs;
	size_t  numberOfSteps           = numberOfStepsForFrequency(parameters);
	double  maturityTime            = parameters->maturityTime;
	double  correlation             = parameters->correlation;
	double  initialPortfolioValue   = parameters->initialPortfolioValue;

	calculateAllOutputs = (outputSelect == kOutputVariableIndexMax);

	/*
	 *	As in `calculateOutputUxHw`, each output below re-simulates its own
	 *	independent batch of `numberOfMonteCarloIterations` correlated
	 *	Brownian motion paths, matching the original combined
	 *	implementation.
	 */
	if (calculateAllOutputs || outputSelect == kOutputVariableIndexPriceAtBrownianPathEnd)
	{
		stockPriceAtMaturity = correlatedBrownianMotionMonteCarlo(
			numberOfMonteCarloIterations,
			numberOfSteps,
			maturityTime,
			correlation,
			initialPortfolioValue,
			monteCarloOutputSamples
		);

		result = outputVariables[kOutputVariableIndexPriceAtBrownianPathEnd] = stockPriceAtMaturity;
	}

	if (calculateAllOutputs || outputSelect == kOutputVariableIndexCallOptionPrice)
	{
		double *    payoffsOut;
		double      payoff;

		correlatedBrownianMotionMonteCarlo(
			numberOfMonteCarloIterations,
			numberOfSteps,
			maturityTime,
			correlation,
			initialPortfolioValue,
			monteCarloOutputSamples
		);

		/*
		 *	Overwrite samples with payoffs only when this is the selected
		 *	output; otherwise preserve the stock prices for the put and
		 *	Value at Risk sections.
		 */
		payoffsOut = (outputSelect == kOutputVariableIndexCallOptionPrice)
		            ? monteCarloOutputSamples
		            : NULL;
		payoff = callOptionPayoffMonteCarlo(
			payoffsOut,
			monteCarloOutputSamples,
			numberOfMonteCarloIterations,
			parameters->strikePrice
		);

		result = outputVariables[kOutputVariableIndexCallOptionPrice] = payoff;
	}

	if (calculateAllOutputs || outputSelect == kOutputVariableIndexPutOptionPrice)
	{
		double *    payoffsOut;
		double      payoff;

		correlatedBrownianMotionMonteCarlo(
			numberOfMonteCarloIterations,
			numberOfSteps,
			maturityTime,
			correlation,
			initialPortfolioValue,
			monteCarloOutputSamples
		);

		payoffsOut = (outputSelect == kOutputVariableIndexPutOptionPrice)
		            ? monteCarloOutputSamples
		            : NULL;
		payoff = putOptionPayoffMonteCarlo(
			payoffsOut,
			monteCarloOutputSamples,
			numberOfMonteCarloIterations,
			parameters->strikePrice
		);

		result = outputVariables[kOutputVariableIndexPutOptionPrice] = payoff;
	}

	if (calculateAllOutputs || outputSelect == kOutputVariableIndexValueAtRisk)
	{
		correlatedBrownianMotionMonteCarlo(
			numberOfMonteCarloIterations,
			numberOfSteps,
			maturityTime,
			correlation,
			initialPortfolioValue,
			monteCarloOutputSamples
		);

		/*
		 *	As in `calculateOutputUxHw`, the returns are measured against
		 *	the initial value `W0 * W0` of the product `W1 * W2`.
		 */
		valueAtRisk = computeValueAtRiskMonteCarlo(
			monteCarloOutputSamples,
			numberOfMonteCarloIterations,
			parameters->quantileProbability,
			initialPortfolioValue * initialPortfolioValue
		);

		monteCarloOutputSamples[0] = valueAtRisk;

		result = outputVariables[kOutputVariableIndexValueAtRisk] = valueAtRisk;
	}

	return result;
}

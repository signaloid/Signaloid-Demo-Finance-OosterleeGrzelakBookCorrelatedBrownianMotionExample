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
#include <math.h>
#include "correlated-brownian-motion-monte-carlo.h"
#include "kernel.h"
#include "common.h"

double
correlatedBrownianMotionMonteCarlo(
	size_t      numberOfMonteCarloIterations,
	size_t      numberOfSteps,
	double      maturityTime,
	double      correlation,
	double      initialPortfolioValue,
	double *    monteCarloOutputSamples)
{
	for (size_t jj = 0; jj < numberOfMonteCarloIterations; jj++)
	{
		monteCarloOutputSamples[jj] = correlatedBrownianMotionSinglePath(numberOfSteps, maturityTime, correlation, initialPortfolioValue);
	}

	return monteCarloOutputSamples[numberOfMonteCarloIterations - 1];
}

double
callOptionPayoffMonteCarlo(
	double *        payoffs,
	const double *  stockPricesAtMaturity,
	size_t          numberOfMonteCarloIterations,
	double          strikePrice)
{
	double payoff = 0.0;

	for (size_t ii = 0; ii < numberOfMonteCarloIterations; ii++)
	{
		payoff = fmax(stockPricesAtMaturity[ii] - strikePrice, 0.0);

		if (payoffs != NULL)
		{
			payoffs[ii] = payoff;
		}
	}

	return payoff;
}

double
putOptionPayoffMonteCarlo(
	double *        payoffs,
	const double *  stockPricesAtMaturity,
	size_t          numberOfMonteCarloIterations,
	double          strikePrice)
{
	double payoff = 0.0;

	for (size_t ii = 0; ii < numberOfMonteCarloIterations; ii++)
	{
		payoff = fmax(strikePrice - stockPricesAtMaturity[ii], 0.0);

		if (payoffs != NULL)
		{
			payoffs[ii] = payoff;
		}
	}

	return payoff;
}

double
computeValueAtRiskMonteCarlo(
	const double *  stockPricesAtMaturity,
	size_t          numberOfMonteCarloIterations,
	double          quantileProbability,
	double          initialValue)
{
	double *    simulatedReturns;
	double      valueAtRisk;

	simulatedReturns = (double *) checkedMalloc(
		numberOfMonteCarloIterations * sizeof(double),
		__FILE__,
		__LINE__
	);

	for (size_t ii = 0; ii < numberOfMonteCarloIterations; ii++)
	{
		simulatedReturns[ii] = stockPricesAtMaturity[ii] - initialValue;
	}

	valueAtRisk = calculatePercentageQuantileOfDoubleSamples(
		simulatedReturns,
		quantileProbability,
		numberOfMonteCarloIterations
	);

	free(simulatedReturns);

	return valueAtRisk;
}

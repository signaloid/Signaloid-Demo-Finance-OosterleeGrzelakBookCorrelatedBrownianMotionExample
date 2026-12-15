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

/**
 *	@brief	Calculate and return the final product `W1 * W2` of a pair of
 *		correlated Brownian motion paths, with one independent sample pair
 *		per Monte Carlo iteration.
 *
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo iterations to run.
 *	@param	numberOfSteps			: Number of time steps that will be simulated.
 *	@param	maturityTime			: The maturity time `T` of the path.
 *	@param	correlation			: The correlation `rho` between the two Brownian motion increments.
 *	@param	initialPortfolioValue		: The initial value `W0` of both `W1` and `W2` at `t = 0`.
 *	@param	monteCarloOutputSamples		: A pointer to an array where samples for each different path are stored.
 *	@return	double				: Returns the last element of `monteCarloOutputSamples`.
 */
double
correlatedBrownianMotionMonteCarlo(
	size_t      numberOfMonteCarloIterations,
	size_t      numberOfSteps,
	double      maturityTime,
	double      correlation,
	double      initialPortfolioValue,
	double *    monteCarloOutputSamples);

/**
 *	@brief	Calculate the call option payoff for each Monte Carlo sample as
 *		`fmax(stockPriceAtMaturity - strikePrice, 0)` and write the result
 *		into `payoffs`. `payoffs` and `stockPricesAtMaturity` may alias for
 *		in-place computation. If `payoffs` is `NULL`, the array is not
 *		written but the function still returns the last sample's payoff.
 *
 *	@param	payoffs				: Output array of payoffs (length `numberOfMonteCarloIterations`), or `NULL` to skip writing.
 *	@param	stockPricesAtMaturity		: Input array of stock prices at maturity.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo samples.
 *	@param	strikePrice			: The strike price of the asset.
 *	@return double				: Returns the payoff for the last sample.
 */
double
callOptionPayoffMonteCarlo(
	double *        payoffs,
	const double *  stockPricesAtMaturity,
	size_t          numberOfMonteCarloIterations,
	double          strikePrice);

/**
 *	@brief	Calculate the put option payoff for each Monte Carlo sample as
 *		`fmax(strikePrice - stockPriceAtMaturity, 0)` and write the result
 *		into `payoffs`. `payoffs` and `stockPricesAtMaturity` may alias for
 *		in-place computation. If `payoffs` is `NULL`, the array is not
 *		written but the function still returns the last sample's payoff.
 *
 *	@param	payoffs				: Output array of payoffs (length `numberOfMonteCarloIterations`), or `NULL` to skip writing.
 *	@param	stockPricesAtMaturity		: Input array of stock prices at maturity.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo samples.
 *	@param	strikePrice			: The strike price of the asset.
 *	@return double				: Returns the payoff for the last sample.
 */
double
putOptionPayoffMonteCarlo(
	double *        payoffs,
	const double *  stockPricesAtMaturity,
	size_t          numberOfMonteCarloIterations,
	double          strikePrice);

/**
 *	@brief	Calculate the value at risk (VaR) from an array of Monte Carlo
 *		stock-price-at-maturity samples, by taking the quantile of the
 *		simulated returns (each sample minus `initialValue`) at
 *		the given quantile probability.
 *
 *	@param	stockPricesAtMaturity		: Array of Monte Carlo stock prices at maturity.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo samples.
 *	@param	quantileProbability		: The quantile at which to measure the VaR.
 *	@param	initialValue			: The initial value of the simulated quantity (`W0 * W0`
 *						  for the path product), subtracted from each
 *						  sample to obtain simulated returns.
 *	@return double				: Returns the VaR, which is a scalar value.
 */
double
computeValueAtRiskMonteCarlo(
	const double *  stockPricesAtMaturity,
	size_t          numberOfMonteCarloIterations,
	double          quantileProbability,
	double          initialValue);

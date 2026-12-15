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
 *	@brief	Calculate and return the distribution of the product `W1 * W2` of
 *		a pair of correlated Brownian motion paths, using UxHw
 *		distributional arithmetic. The implementation is an adaptation of
 *		the original Python Code in C.
 *		https://github.com/LechGrzelak/QuantFinanceBook/blob/master/PythonCodes/Chapter%2009/Exe09_14.py
 *
 *	@param	numberOfSteps		: Number of time steps that will be simulated.
 *	@param	maturityTime		: The maturity time `T` of the path.
 *	@param	correlation		: The correlation `rho` between the two Brownian motion increments.
 *	@param	initialPortfolioValue	: The initial value `W0` of both `W1` and `W2` at `t = 0`.
 *	@return	double			: Returns the distribution of `W1 * W2` at path end.
 */
double
correlatedBrownianMotionUxHw(
	size_t  numberOfSteps,
	double  maturityTime,
	double  correlation,
	double  initialPortfolioValue);

/**
 *	@brief	Calculate the call option payoff using UxHw distributional
 *		arithmetic.
 *
 *	@param	stockPriceAtMaturity	: The stock price at maturity of the asset.
 *	@param	strikePrice		: The strike price of the asset.
 *	@return double			: Returns the call option payoff, or a hard `0.0`
 *					  when no part of the distribution is in the money.
 */
double
callOptionPayoffUxHw(double stockPriceAtMaturity, double strikePrice);

/**
 *	@brief	Calculate the put option payoff using UxHw distributional
 *		arithmetic.
 *
 *	@param	stockPriceAtMaturity	: The stock price at maturity of the asset.
 *	@param	strikePrice		: The strike price of the asset.
 *	@return double			: Returns the put option payoff, or a hard `0.0`
 *					  when no part of the distribution is in the money.
 */
double
putOptionPayoffUxHw(double stockPriceAtMaturity, double strikePrice);

/**
 *	@brief	Calculate the value at risk (VaR) using UxHw distributional
 *		arithmetic, based on the given stock price at maturity and the
 *		quantile probability.
 *
 *	@param	stockPriceAtMaturity	: The stock price at maturity of the asset.
 *	@param	quantileProbability	: The quantile at which to measure the VaR.
 *	@param	initialValue		: The initial value of the simulated quantity (`W0 * W0`
 *					  for the path product), subtracted from
 *					  `stockPriceAtMaturity` to obtain simulated returns.
 *	@return double			: Returns the VaR, which is a scalar value.
 */
double
computeValueAtRiskUxHw(double stockPriceAtMaturity, double quantileProbability, double initialValue);

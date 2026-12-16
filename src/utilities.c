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

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include "utilities.h"

/*
 *	The no-OS build has no command line, so it needs no argument parsers.
 */
#ifndef NO_OS_AVAILABLE
/**
 *	@brief	Check that only whitespace is left in a parsed argument.
 *
 *	@param	rest	: The text after the parsed number.
 *	@return		: `true` if `rest` is empty or whitespace, else `false`.
 */
static bool
isOnlyWhitespace(const char *  rest)
{
	while (isspace((unsigned char) *rest))
	{
		rest++;
	}

	return (*rest == '\0');
}

/**
 *	@brief	Parse a whole command-line argument as a finite double.
 *
 *		`parseDoubleChecked()` from the common routines reads the number at
 *		the start of its argument, ignores the rest, and accepts "nan" and
 *		"inf". A command-line value must be one finite number, so here
 *		"0.05oops", "nan" and "inf" are errors. Surrounding whitespace is
 *		allowed.
 *
 *	@param	argument	: The argument.
 *	@param	value		: Receives the value. Left unchanged on error.
 *	@return			: `kCommonConstantReturnTypeSuccess` if successful, else `kCommonConstantReturnTypeError`.
 */
static CommonConstantReturnType
parseCommandLineDouble(const char *  argument, double *  value)
{
	char *  end     = NULL;
	double  parsed  = strtod(argument, &end);

	/*
	 *	`isfinite()` also rejects overflow, where `strtod()` returns HUGE_VAL.
	 *	Underflow gives the closest representable value, which is accepted.
	 */
	if ((end == argument) || !isfinite(parsed) || !isOnlyWhitespace(end))
	{
		return kCommonConstantReturnTypeError;
	}

	*value = parsed;

	return kCommonConstantReturnTypeSuccess;
}

/**
 *	@brief	Parse a whole command-line argument as an `int`.
 *
 *		`parseIntChecked()` from the common routines reads the integer at
 *		the start of its argument and ignores the rest. A command-line
 *		value must be one integer, so here "2.5" and "10oops" are errors.
 *		Surrounding whitespace is allowed.
 *
 *	@param	argument	: The argument.
 *	@param	value		: Receives the value. Left unchanged on error.
 *	@return			: `kCommonConstantReturnTypeSuccess` if successful, else `kCommonConstantReturnTypeError`.
 */
static CommonConstantReturnType
parseCommandLineInt(const char *  argument, int *  value)
{
	char *  end     = NULL;
	long    parsed  = 0;

	errno   = 0;
	parsed  = strtol(argument, &end, 10);

	if ((end == argument) || (errno == ERANGE) || (parsed < INT_MIN) || (parsed > INT_MAX) || !isOnlyWhitespace(end))
	{
		return kCommonConstantReturnTypeError;
	}

	*value = (int) parsed;

	return kCommonConstantReturnTypeSuccess;
}
#endif /* NO_OS_AVAILABLE */

void
printUsage(void)
{
	fprintf(stderr, "Example: Correlated Brownian Motion Application Use Case - Signaloid version\n");
	fprintf(stderr, "Usage: Valid command-line arguments are:\n");
	fprintf(
		stderr,
		"\t[-o, --output <Path to output CSV file : str>] (Specify the output file.)\n"
		"\t[-S, --select-output <output : int (Default: %d)>] (Compute 0-indexed output. Calculate all possible outputs if equal to %d.)\n"
		"\t[-M, --multiple-executions <Number of executions : int (Default: 1)>] (Number of Monte Carlo iterations.)\n"
		"\t[-T, --time] (Timing mode: Times and prints the timing of the kernel execution.)\n"
		"\t[-j, --json] (Print output in JSON format.)\n"
		"\t[-h, --help] (Display this help message.)\n"
		"\t[--frequency, --frequency-index <frequency : int (Default: %d)>] (Time step frequency: 0=daily, 1=monthly, 2=yearly.)\n"
		"\t[--maturity-time, --maturity-time-years <maturity time : double (Default: %lf)>] (Simulation time horizon in years.)\n"
		"\t[--initial-value, --initial-portfolio-value <initial value : double (Default: %lf)>] (Initial value W0 of both correlated paths.)\n"
		"\t[--rho, --correlation <correlation : double (Default: %lf)>] (Correlation between the two Brownian motion increments, in [-1, 1].)\n"
		"\t[--strike, --strike-price <strike price : double (Default: %lf)>] (Strike price for options.)\n"
		"\t[--quantile, --quantile-probability <quantile : double (Default: %lf)>] (Quantile probability for Value at Risk.)\n",
		kOutputVariableIndexMax,
		kOutputVariableIndexMax,
		kCorrelatedBrownianMotionConfigFrequencyIndexDays,
		kCorrelatedBrownianMotionConfigDefaultT,
		(double) kCorrelatedBrownianMotionConfigW0,
		kCorrelatedBrownianMotionConfigRho,
		(double) kCorrelatedBrownianMotionConfigDefaultStrikePrice,
		kCorrelatedBrownianMotionConfigDefaultQuantileProbability
	);
	fprintf(stderr, "\n");

	return;
}

/**
 *	@brief	Set the default values for the command-line arguments.
 *
 *	@param	arguments	: command-line arguments pointer.
 *	@return			: `kCommonConstantReturnTypeSuccess` if successful,
 *					else `kCommonConstantReturnTypeError`.
 */
CommonConstantReturnType
setDefaultCommandLineArguments(CommandLineArguments * arguments)
{
	/*
	 *	Older GCC versions have a bug which gives a spurious warning for
	 *	the C universal zero initializer `{0}`. Any workaround makes the
	 *	code less portable or prevents the common code from adding new
	 *	fields to the `CommonCommandLineArguments` struct. Therefore, we
	 *	surpress this warning.
	 *
	 *	See https://gcc.gnu.org/bugzilla/show_bug.cgi?id=53119.
	 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-braces"

	*arguments = (CommandLineArguments)
	{
		.common             = (CommonCommandLineArguments) { 0 },
		.kernelParameters   = (KernelParameters) {
			.frequencyIndex         = kCorrelatedBrownianMotionConfigFrequencyIndexDays,
			.maturityTime           = kCorrelatedBrownianMotionConfigDefaultT,
			.initialPortfolioValue  = kCorrelatedBrownianMotionConfigW0,
			.correlation            = kCorrelatedBrownianMotionConfigRho,
			.strikePrice            = kCorrelatedBrownianMotionConfigDefaultStrikePrice,
			.quantileProbability    = kCorrelatedBrownianMotionConfigDefaultQuantileProbability,
		},
	};
#pragma GCC diagnostic pop

	return kCommonConstantReturnTypeSuccess;
}

#ifdef NO_OS_AVAILABLE
CommonConstantReturnType
setNoOSCommandLineArguments(CommandLineArguments * arguments)
{
	if (arguments == NULL)
	{
		fputs("Error: The provided pointer to arguments is NULL.\n", stderr);

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	Start from the defaults so that every field is initialized, then
	 *	override the ones the no-OS build fixes. The `common` sub-struct is
	 *	zeroed by this call, so it is set explicitly below.
	 */
	if (setDefaultCommandLineArguments(arguments) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	arguments->common.numberOfMonteCarloIterations  = 1;
	arguments->common.outputSelect                  = kOutputVariableIndexMax;
	arguments->common.isTimingEnabled               = false;
	arguments->common.isMonteCarloMode              = false;
	arguments->common.isOutputJSONMode              = false;
	arguments->common.isWriteToFileEnabled          = false;
	arguments->kernelParameters.frequencyIndex      = kCorrelatedBrownianMotionConfigFrequencyIndexDays;
	arguments->kernelParameters.maturityTime        = kCorrelatedBrownianMotionConfigNoOSMaturityTime;

	return kCommonConstantReturnTypeSuccess;
}
#endif

CommonConstantReturnType
getCommandLineArguments(
	int                     argc,
	char *                  argv[],
	CommandLineArguments *  arguments)
{
#ifdef NO_OS_AVAILABLE
	/*
	 *	The no-OS build has no command line to parse, so ignore `argc` and
	 *	`argv` and use the hard-coded configuration instead.
	 */
	(void) argc;
	(void) argv;

	puts("Using hard coded command line arguments");

	return setNoOSCommandLineArguments(arguments);

#else
	const char *    frequencyIndexArg           = NULL;
	const char *    maturityTimeArg             = NULL;
	const char *    initialPortfolioValueArg    = NULL;
	const char *    correlationArg              = NULL;
	const char *    strikePriceArg              = NULL;
	const char *    quantileProbabilityArg      = NULL;

	DemoOption demoSpecificOptions[] = {
		{ .opt = "frequency",     .optAlternative = "frequency-index",         .hasArg = true, .foundArg = &frequencyIndexArg,        .foundOpt = NULL },
		{ .opt = "maturity-time", .optAlternative = "maturity-time-years",     .hasArg = true, .foundArg = &maturityTimeArg,          .foundOpt = NULL },
		{ .opt = "initial-value", .optAlternative = "initial-portfolio-value", .hasArg = true, .foundArg = &initialPortfolioValueArg, .foundOpt = NULL },
		{ .opt = "rho",           .optAlternative = "correlation",             .hasArg = true, .foundArg = &correlationArg,           .foundOpt = NULL },
		{ .opt = "strike",        .optAlternative = "strike-price",            .hasArg = true, .foundArg = &strikePriceArg,           .foundOpt = NULL },
		{ .opt = "quantile",      .optAlternative = "quantile-probability",    .hasArg = true, .foundArg = &quantileProbabilityArg,   .foundOpt = NULL },
		{ 0 },
	};

	if (arguments == NULL)
	{
		fprintf(stderr, "Arguments pointer is NULL.\n");

		return kCommonConstantReturnTypeError;
	}

	if (setDefaultCommandLineArguments(arguments) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	if (parseArgs(argc, argv, &arguments->common, demoSpecificOptions) != 0)
	{
		fprintf(stderr, "Parsing command-line arguments failed\n");
		printUsage();

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	Process command-line arguments
	 */
	if (arguments->common.isHelpEnabled)
	{
		printUsage();

		exit(EXIT_SUCCESS);
	}

	if (arguments->common.isInputFromFileEnabled)
	{
		fprintf(stderr, "Reading inputs from CSV file is not currently supported\n");

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	Write to output file is not supported in MonteCarlo Mode.
	 */
	if (arguments->common.isWriteToFileEnabled && arguments->common.isMonteCarloMode)
	{
		fprintf(stderr, "Writing to output file is not supported in MonteCarlo Mode.\n");

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isVerbose)
	{
		fprintf(stderr, "Warning: Verbose mode not supported. Continuing in non-verbose mode.\n");
	}

	/*
	 *	If no output selected from CLA, set the print all value as default.
	 */
	if (!arguments->common.isOutputSelected)
	{
		arguments->common.outputSelect = kOutputVariableIndexMax;
	}

	/*
	 *	If a single output is selected, we must be in Monte Carlo mode.
	 */
	if (arguments->common.outputSelect > kOutputVariableIndexMax)
	{
		fprintf(
			stderr,
			"Output select value (-S option) is greater than the possible number of outputs: Provided %zd. Max: %d\n",
			arguments->common.outputSelect,
			kOutputVariableIndexMax
		);

		return kCommonConstantReturnTypeError;
	}
	/*
	 *	When all outputs are selected, we cannot be in Monte Carlo mode.
	 */
	else if (arguments->common.outputSelect == kOutputVariableIndexMax)
	{
		if (arguments->common.isMonteCarloMode)
		{
			fprintf(stderr, "Error: Please select a single output when in Monte Carlo mode.\n");

			return kCommonConstantReturnTypeError;
		}
	}

	/*
	 *	Process the demo-specific command-line arguments.
	 */
	if (frequencyIndexArg != NULL)
	{
		int frequencyIndex;

		if (parseCommandLineInt(frequencyIndexArg, &frequencyIndex) != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: The frequency index (--frequency) must be an integer.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		if (frequencyIndex < 0 || frequencyIndex >= kCorrelatedBrownianMotionConfigFrequencyIndexMax)
		{
			fprintf(stderr, "Error: The frequency index (--frequency) must be 0 (daily), 1 (monthly), or 2 (yearly).\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}
		arguments->kernelParameters.frequencyIndex = (unsigned int) frequencyIndex;
	}

	if (maturityTimeArg != NULL)
	{
		double maturityTime;

		if (parseCommandLineDouble(maturityTimeArg, &maturityTime) != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: The maturity time (--maturity-time) must be a real number.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		if (maturityTime <= 0.0)
		{
			fprintf(stderr, "Error: The maturity time (--maturity-time) must be positive.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}
		arguments->kernelParameters.maturityTime = maturityTime;
	}

	if (initialPortfolioValueArg != NULL)
	{
		double initialPortfolioValue;

		if (parseCommandLineDouble(initialPortfolioValueArg, &initialPortfolioValue) != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: The initial portfolio value (--initial-value) must be a real number.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}
		arguments->kernelParameters.initialPortfolioValue = initialPortfolioValue;
	}

	if (correlationArg != NULL)
	{
		double correlation;

		if (parseCommandLineDouble(correlationArg, &correlation) != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: The correlation (--rho) must be a real number.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		if (correlation < -1.0 || correlation > 1.0)
		{
			fprintf(stderr, "Error: The correlation (--rho) must be in the range [-1, 1].\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}
		arguments->kernelParameters.correlation = correlation;
	}

	if (strikePriceArg != NULL)
	{
		double strikePrice;

		if (parseCommandLineDouble(strikePriceArg, &strikePrice) != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: The strike price (--strike) must be a real number.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}
		arguments->kernelParameters.strikePrice = strikePrice;
	}

	if (quantileProbabilityArg != NULL)
	{
		double quantileProbability;

		if (parseCommandLineDouble(quantileProbabilityArg, &quantileProbability) != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: The quantile probability (--quantile) must be a real number.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		if (quantileProbability <= 0.0 || quantileProbability >= 1.0)
		{
			fprintf(stderr, "Error: The quantile probability (--quantile) must be in the range (0, 1).\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}
		arguments->kernelParameters.quantileProbability = quantileProbability;
	}

	return kCommonConstantReturnTypeSuccess;

#endif
}

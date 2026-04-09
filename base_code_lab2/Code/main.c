#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <stdbool.h>

#include "token.h"
#include "queue.h"
#include "stack.h"

/**
 * Utilities function to print the token queues
 */
void print_token(const void *element, void *file_output);
void print_queue(FILE *output, Queue *queue);

/**
 * Function to be written by students
 */
bool isSymbol(char c)
{
	return (c == '+' || c == '-' || c == '*' || c == '/' || c == '^' || c == '(' || c == ')');
}

Queue *stringToTokenQueue(const char *expression)
{
	Queue *tokenQueue = create_queue();
	const char *current = expression;

	while (*current != '\0')
	{
		while (*current == ' ' || *current == '\n')
		{
			current++;
		}

		if (*current != '\0')
		{
			int length = 0;

			if (isSymbol(*current))
			{
				length = 1;
				Token *token = create_token_from_string(current, length);
				tokenQueue = queue_push(tokenQueue, token);
				current += length;
			}
			else
			{
				const char *start = current;

				while (*current != '\0' &&
					   !isSymbol(*current) &&
					   *current != ' ' &&
					   *current != '\n')
				{
					current++;
					length++;
				}

				Token *token = create_token_from_string(start, length);
				tokenQueue = queue_push(tokenQueue, token);
			}
		}
	}

	return tokenQueue;
}

void free_token(const void *element, void *unused)
{
	(void)unused;
	Token *token = (Token *)element;
	delete_token(&token);
}

void freeTokenQueue(Queue *queue)
{
	queue_map(queue, free_token, NULL);
	delete_queue(&queue);
}

// Programme shuntingYard

Queue *shuntingYard(Queue *infixQueue)
{
	Queue *postfixQueue = create_queue();
	Stack *operatorStack = create_stack(64);

	while (!queue_empty(infixQueue))
	{
		Token *currentToken = (Token *)queue_top(infixQueue);
		infixQueue = queue_pop(infixQueue);

		if (token_is_number(currentToken))
		{
			postfixQueue = queue_push(postfixQueue, currentToken);
		}
		else if (token_is_operator(currentToken))
		{
			while (!stack_empty(operatorStack) &&
				   token_is_operator(stack_top(operatorStack)) &&
				   (token_operator_priority(stack_top(operatorStack)) > token_operator_priority(currentToken) ||
					(token_operator_priority(stack_top(operatorStack)) == token_operator_priority(currentToken) &&
					 token_operator_leftAssociative(currentToken))))
			{
				Token *topToken = (Token *)stack_top(operatorStack);
				operatorStack = stack_pop(operatorStack);
				postfixQueue = queue_push(postfixQueue, topToken);
			}
			operatorStack = stack_push(operatorStack, currentToken);
		}
		else if (token_is_parenthesis(currentToken) && token_parenthesis(currentToken) == '(')
		{
			operatorStack = stack_push(operatorStack, currentToken);
		}
		else if (token_is_parenthesis(currentToken) && token_parenthesis(currentToken) == ')')
		{
			while (!stack_empty(operatorStack) &&
				   !(token_is_parenthesis(stack_top(operatorStack)) &&
					 token_parenthesis(stack_top(operatorStack)) == '('))
			{
				Token *topToken = (Token *)stack_top(operatorStack);
				operatorStack = stack_pop(operatorStack);
				postfixQueue = queue_push(postfixQueue, topToken);
			}

			if (!stack_empty(operatorStack) &&
				token_is_parenthesis(stack_top(operatorStack)) &&
				token_parenthesis(stack_top(operatorStack)) == '(')
			{
				operatorStack = stack_pop(operatorStack);
			}
			else
			{
				fprintf(stderr, "Erreur : parenthèses non appariées\n");
			}
		}
	}

	while (!stack_empty(operatorStack))
	{
		Token *token = (Token *)stack_top(operatorStack);
		operatorStack = stack_pop(operatorStack);

		if (token_is_parenthesis(token))
		{
			fprintf(stderr, "Erreur : parenthèses non appariées\n");
			delete_token(&token);
		}
		else
		{
			postfixQueue = queue_push(postfixQueue, token);
		}
	}

	delete_stack(&operatorStack);
	return postfixQueue;
}

Token *evaluateOperator(Token *left, Token *operator, Token *right)
{
	float a = token_value(left);
	float b = token_value(right);
	float result;
	char op = token_operator(operator);

	switch (op)
	{
	case '+':
		result = a + b;
		break;
	case '-':
		result = a - b;
		break;
	case '*':
		result = a * b;
		break;
	case '/':
		result = a / b;
		break;
	case '^':
		result = powf(a, b);
		break;
	default:
		fprintf(stderr, "Opérateur inconnu : %c\n", op);
		result = 0;
	}

	delete_token(&left);
	delete_token(&operator);
	delete_token(&right);

	return create_token_from_value(result);
}

float evaluateExpression(Queue *postfixQueue)
{
	Stack *valueStack = create_stack(64);

	while (!queue_empty(postfixQueue))
	{
		Token *token = (Token *)queue_top(postfixQueue);
		postfixQueue = queue_pop(postfixQueue);

		if (token_is_number(token))
		{
			valueStack = stack_push(valueStack, token);
		}
		else if (token_is_operator(token))
		{
			Token *right = (Token *)stack_top(valueStack);
			valueStack = stack_pop(valueStack);

			Token *left = (Token *)stack_top(valueStack);
			valueStack = stack_pop(valueStack);

			Token *res = evaluateOperator(left, token, right);
			valueStack = stack_push(valueStack, res);
		}
	}

	Token *resultToken = (Token *)stack_top(valueStack);
	valueStack = stack_pop(valueStack);

	float result = token_value(resultToken);
	delete_token(&resultToken);
	delete_stack(&valueStack);

	return result;
}

void computeExpressions(FILE *input)
{
	char *line = NULL;
	size_t capacity = 0;
	ssize_t length;

	while ((length = getline(&line, &capacity, input)) != -1)
	{
		if (length == 1 && line[0] == '\n')
			continue;

		printf("\nInput    : %s", line);

		Queue *tokens = stringToTokenQueue(line);

		printf("Infix    : ");
		print_queue(stdout, tokens);

		Queue *postfix = shuntingYard(tokens);
		delete_queue(&tokens);

		printf("\nPostfix  : ");
		print_queue(stdout, postfix);
		printf("\n");

		Queue *tokensCopy = stringToTokenQueue(line);
		Queue *postfixCopy = shuntingYard(tokensCopy);
		delete_queue(&tokensCopy);

		float value = evaluateExpression(postfixCopy);
		printf("Evaluate : %f\n", value);

		freeTokenQueue(postfix);
	}

	free(line);
}

int main(int argc, char **argv)
{
	if (argc < 2)
	{
		fprintf(stderr, "usage : %s filename\n", argv[0]);
		return 1;
	}

	FILE *input = fopen(argv[1], "r");

	if (!input)
	{
		perror(argv[1]);
		return 1;
	}

	computeExpressions(input);

	fclose(input);
	return 0;
}

void print_token(const void *e, void *user_param)
{
	FILE *f = (FILE *)user_param;
	Token *t = (Token *)e;
	token_dump(f, t);
}

void print_queue(FILE *f, Queue *q)
{

	fprintf(f, "(%d) --  ", queue_size(q));
	queue_map(q, print_token, f);
}

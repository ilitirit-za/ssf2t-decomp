/* Unit tests of netplay::input_queue: confirmations in order, predictions, mispredictions, forgetting */
#define CHECK_MAIN
#include "check.h"

#include "netplay/input_queue.h"

using netplay::input_queue;

static const uint8_t A[2] = { 1, 2 }, B[2] = { 3, 4 }, ZERO[2] = { 0, 0 };

TEST(confirms_in_order_and_refuses_gaps)
{
	input_queue queue(2);
	CHECK_EQ(queue.last_confirmed(), netplay::no_frame);
	CHECK(queue.confirm(0, A));
	CHECK(queue.confirm(1, B));
	CHECK(!queue.confirm(3, A));
	CHECK_EQ(queue.last_confirmed(), 1);
	CHECK(queue.confirm(1, A));    // a repeat is accepted and ignored
	CHECK_EQ(queue.confirmed(1)[0], B[0]);
}

TEST(predicts_nothing_before_the_first_input)
{
	input_queue queue(2);
	CHECK(std::memcmp(queue.input_for(0), ZERO, 2) == 0);
}

TEST(predicts_the_last_confirmed_input)
{
	input_queue queue(2);
	queue.confirm(0, A);
	CHECK(std::memcmp(queue.input_for(5), A, 2) == 0);
}

TEST(a_wrong_prediction_is_reported_at_its_frame)
{
	input_queue queue(2);
	queue.confirm(0, A);
	queue.input_for(1);
	queue.input_for(2);
	queue.confirm(1, A);    // as predicted
	CHECK_EQ(queue.first_misprediction(), netplay::no_frame);
	queue.confirm(2, B);    // not as predicted
	CHECK_EQ(queue.first_misprediction(), 2);
	queue.clear_misprediction();
	CHECK_EQ(queue.first_misprediction(), netplay::no_frame);
}

TEST(the_earliest_misprediction_wins)
{
	input_queue queue(2);
	queue.confirm(0, A);
	for (int at = 1; at <= 4; at++)
		queue.input_for(at);
	queue.confirm(1, B);
	queue.confirm(2, A);
	CHECK_EQ(queue.first_misprediction(), 1);
}

TEST(a_frame_run_again_records_its_new_prediction)
{
	input_queue queue(2);
	queue.input_for(1);     // predicted nothing
	queue.confirm(0, B);
	queue.input_for(1);     // run again: predicted B now
	queue.confirm(1, B);
	CHECK_EQ(queue.first_misprediction(), netplay::no_frame);
}

TEST(forgetting_keeps_the_prediction)
{
	input_queue queue(2);
	for (int at = 0; at < 10; at++)
		queue.confirm(at, at % 2 ? A : B);
	queue.forget_before(20);
	CHECK(queue.confirmed(3) == nullptr);
	CHECK(queue.confirmed(9) != nullptr);
	CHECK(std::memcmp(queue.input_for(11), A, 2) == 0);
}

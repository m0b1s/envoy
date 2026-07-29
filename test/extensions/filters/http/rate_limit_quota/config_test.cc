#include <memory>
#include <string>

#include "envoy/extensions/filters/http/rate_limit_quota/v3/rate_limit_quota.pb.h"
#include "envoy/type/v3/ratelimit_strategy.pb.h"
#include "envoy/type/v3/ratelimit_strategy.pb.validate.h"
#include "envoy/http/filter_factory.h"

#include "source/common/protobuf/message_validator_impl.h"
#include "source/extensions/filters/http/rate_limit_quota/config.h"
#include "source/extensions/filters/http/rate_limit_quota/filter_persistence.h"

#include "test/extensions/filters/http/rate_limit_quota/client_test_utils.h"
#include "test/mocks/http/mocks.h"
#include "test/test_common/utility.h"

#include "gmock/gmock.h"
#include "gtest/gtest.h"

namespace Envoy {
namespace Extensions {
namespace HttpFilters {
namespace RateLimitQuota {
namespace {

TEST(RateLimitQuotaFilterConfigTest, RateLimitQuotaFilterWithCorrectProto) {
  std::string filter_config_yaml = R"EOF(
  rlqs_server:
    envoy_grpc:
      cluster_name: "rate_limit_quota_server"
  domain: test
  bucket_matchers:
    matcher_list:
      matchers:
        # Assign requests with header['env'] set to 'staging' to the bucket { name: 'staging' }
        predicate:
          single_predicate:
            input:
              typed_config:
                "@type": type.googleapis.com/envoy.type.matcher.v3.HttpRequestHeaderMatchInput
                header_name: environment
            value_match:
              exact: staging
        on_match:
          action:
            name: rate_limit_quota
            typed_config:
              "@type": type.googleapis.com/envoy.extensions.filters.http.rate_limit_quota.v3.RateLimitQuotaBucketSettings
              bucket_id_builder:
                bucket_id_builder:
                  "name":
                      string_value: "prod"
              reporting_interval: 60s
  )EOF";
  envoy::extensions::filters::http::rate_limit_quota::v3::RateLimitQuotaFilterConfig filter_config;
  TestUtility::loadFromYaml(filter_config_yaml, filter_config);

  // Handle the global client's creation by expecting the underlying async grpc
  // client creation. getOrThrow fails otherwise.
  auto mock_stream_client = std::make_unique<RateLimitTestClient>();
  mock_stream_client->expectClientCreationWithFactory();

  Http::MockFilterChainFactoryCallbacks filter_callback;
  EXPECT_CALL(filter_callback, addStreamFilter(_));

  RateLimitQuotaFilterFactory factory;
  std::string stats_prefix = "test";
  Http::FilterFactoryCb cb = factory.createFilterFactoryFromProtoTyped(
      filter_config, stats_prefix, mock_stream_client->context_);
  cb(filter_callback);

  GlobalTlsStores::clear();
}

TEST(RateLimitQuotaFilterConfigTest, RateLimitQuotaFilterWithRequestsPercentageFallback) {
  std::string filter_config_yaml = R"EOF(
  rlqs_server:
    envoy_grpc:
      cluster_name: "rate_limit_quota_server"
  domain: test
  bucket_matchers:
    matcher_list:
      matchers:
        predicate:
          single_predicate:
            input:
              typed_config:
                "@type": type.googleapis.com/envoy.type.matcher.v3.HttpRequestHeaderMatchInput
                header_name: environment
            value_match:
              exact: staging
        on_match:
          action:
            name: rate_limit_quota
            typed_config:
              "@type": type.googleapis.com/envoy.extensions.filters.http.rate_limit_quota.v3.RateLimitQuotaBucketSettings
              bucket_id_builder:
                bucket_id_builder:
                  "name":
                    string_value: "prod"
              no_assignment_behavior:
                fallback_rate_limit:
                  requests_percentage:
                    allowed_request_percentage:
                      numerator: 25
                      denominator: HUNDRED
              expired_assignment_behavior:
                fallback_rate_limit:
                  requests_percentage:
                    allowed_request_percentage:
                      numerator: 100
                      denominator: HUNDRED
              reporting_interval: 60s
  )EOF";
  envoy::extensions::filters::http::rate_limit_quota::v3::RateLimitQuotaFilterConfig filter_config;
  TestUtility::loadFromYaml(filter_config_yaml, filter_config);

  auto mock_stream_client = std::make_unique<RateLimitTestClient>();
  mock_stream_client->expectClientCreationWithFactory();

  Http::MockFilterChainFactoryCallbacks filter_callback;
  EXPECT_CALL(filter_callback, addStreamFilter(_));

  RateLimitQuotaFilterFactory factory;
  std::string stats_prefix = "test";
  Http::FilterFactoryCb cb = factory.createFilterFactoryFromProtoTyped(
      filter_config, stats_prefix, mock_stream_client->context_);
  cb(filter_callback);

  GlobalTlsStores::clear();
}

TEST(RateLimitQuotaFilterConfigTest, RateLimitStrategyRequestsPercentageValidation) {
  envoy::type::v3::RateLimitStrategy valid_strategy;
  auto* percentage =
      valid_strategy.mutable_requests_percentage()->mutable_allowed_request_percentage();
  percentage->set_numerator(50);
  percentage->set_denominator(envoy::type::v3::FractionalPercent::HUNDRED);
  TestUtility::validate(valid_strategy);

  envoy::type::v3::RateLimitStrategy invalid_strategy;
  invalid_strategy.mutable_requests_percentage();
  EXPECT_THROW(TestUtility::validate(invalid_strategy), ProtoValidationException);
}

TEST(RateLimitQuotaFilterConfigTest, RateLimitQuotaFilterWithInvalidMatcher) {
  std::string filter_config_yaml = R"EOF(
  rlqs_server:
    envoy_grpc:
      cluster_name: "rate_limit_quota_server"
  domain: test
  bucket_matchers:
    matcher_list:
      matchers:
        # Assign requests with header['env'] set to 'staging' to the bucket { name: 'staging' }
        predicate:
          single_predicate:
            input:
              name: input_not_found
              typed_config:
                "@type": type.googleapis.com/google.protobuf.StringValue
            value_match:
              exact: 3.14
        on_match:
          action:
            name: rate_limit_quota
            typed_config:
              "@type": type.googleapis.com/envoy.extensions.filters.http.rate_limit_quota.v3.RateLimitQuotaBucketSettings
              bucket_id_builder:
                bucket_id_builder:
                  "name":
                      string_value: "prod"
              reporting_interval: 60s
  )EOF";
  envoy::extensions::filters::http::rate_limit_quota::v3::RateLimitQuotaFilterConfig filter_config;
  TestUtility::loadFromYaml(filter_config_yaml, filter_config);

  // Handle the global client's creation by expecting the underlying async grpc
  // client creation. getOrThrow fails otherwise.
  auto mock_stream_client = std::make_unique<RateLimitTestClient>();

  RateLimitQuotaFilterFactory factory;
  std::string stats_prefix = "test";
  EXPECT_THROW_WITH_REGEX(factory.createFilterFactoryFromProtoTyped(filter_config, stats_prefix,
                                                                    mock_stream_client->context_),
                          EnvoyException,
                          "Didn't find a registered implementation.*'input_not_found'");
}

TEST(RateLimitQuotaFilterConfigTest, RateLimitQuotaFilterWithInvalidGrpcClient) {
  std::string filter_config_yaml = R"EOF(
  rlqs_server:
    envoy_grpc:
      cluster_name: "rate_limit_quota_server"
  domain: test
  bucket_matchers:
    matcher_list:
      matchers:
        # Assign requests with header['env'] set to 'staging' to the bucket { name: 'staging' }
        predicate:
          single_predicate:
            input:
              typed_config:
                "@type": type.googleapis.com/envoy.type.matcher.v3.HttpRequestHeaderMatchInput
                header_name: environment
            value_match:
              exact: staging
        on_match:
          action:
            name: rate_limit_quota
            typed_config:
              "@type": type.googleapis.com/envoy.extensions.filters.http.rate_limit_quota.v3.RateLimitQuotaBucketSettings
              bucket_id_builder:
                bucket_id_builder:
                  "name":
                      string_value: "prod"
              reporting_interval: 60s
  )EOF";
  envoy::extensions::filters::http::rate_limit_quota::v3::RateLimitQuotaFilterConfig filter_config;
  TestUtility::loadFromYaml(filter_config_yaml, filter_config);

  auto mock_stream_client = std::make_unique<RateLimitTestClient>();
  mock_stream_client->failClientCreationWithFactory();

  RateLimitQuotaFilterFactory factory;
  std::string stats_prefix = "test";
  EXPECT_THROW_WITH_REGEX(factory.createFilterFactoryFromProtoTyped(filter_config, stats_prefix,
                                                                    mock_stream_client->context_),
                          EnvoyException, "Mock client creation failure");
}

} // namespace
} // namespace RateLimitQuota
} // namespace HttpFilters
} // namespace Extensions
} // namespace Envoy

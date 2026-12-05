// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#pragma once
#include <cymcp/resources.hpp>

namespace cyinsights {
// The historical registry remains authoritative. Discovery uses exactly one
// qualified name per operation, with no duplicate aliases inflating counts.
std::string QualifiedAiName(const std::string&);
std::shared_ptr<cymcp::Registry> CategorizedAiRegistry(std::shared_ptr<const cymcp::Registry>);
cymcp::ToolGatewayOptions AiGatewayOptions(const cymcp::Json& documentation,
    const std::filesystem::path& documentation_directory,
    const std::shared_ptr<cymcp::ResourceRegistry>& resources);
// Both gateways keep the application's resource store and original CallContext.
std::shared_ptr<const cymcp::Registry> MakeAiGateway(
    std::shared_ptr<const cymcp::Registry>, const cymcp::ToolGatewayOptions&,
    const std::shared_ptr<cymcp::ResourceRegistry>&, bool code_mode);
}

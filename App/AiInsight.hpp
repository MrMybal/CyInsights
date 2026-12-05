// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#pragma once
#include <cymcp/insight.hpp>
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/CyInsight.hpp>
#include <cstdlib>
#include <cstdio>
#endif
namespace cyinsights {
// Declare before application objects: all producers stop before this session.
class AiInsightSession {
#if CYMCP_INSIGHT_ENABLED
    cyi::Session session_;
#endif
public:
    AiInsightSession() {
#if CYMCP_INSIGHT_ENABLED
        if (const char* path=std::getenv("CYINSIGHTS_TRACE_FILE");path&&*path) {
            cyi::Config config;config.file=path;std::string error;
            if (!session_.Start(config,error)) std::fputs("CyInsights: cannot start diagnostic capture\n",stderr);
        }
#endif
    }
};
}

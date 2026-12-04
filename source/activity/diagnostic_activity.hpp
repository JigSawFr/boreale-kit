// DiagnosticActivity — developer mode: the diagnostic report (firmware, clocks,
// every pctl query) read on the console itself; Y saves it like Help & diagnostics ›
// Export a diagnostic report, X sends it online like Send a report online, R shows it as QR codes.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <aurore.hpp>
#include <memory>
#include <string>

class DiagnosticActivity : public aurore::Activity
{
  public:
    CONTENT_FROM_XML_RES("activity/diagnostic.xml");

    ~DiagnosticActivity() override;

    void onContentAvailable() override;

  private:
    void fill();           // the report's lines, once it is built
    void registerKeys();   // Y, R, X: they act on the report once it is there

    std::string report;
    // Turns false when the screen is gone, for a report that arrives after.
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);

    AURORE_BIND(aurore::Box, list, "dg_list");
};

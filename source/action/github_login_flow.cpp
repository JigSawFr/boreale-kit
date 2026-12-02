// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include "action/github_login_flow.hpp"
#include "kit_text.hpp"

#include <atomic>
#include <aurore.hpp>
#include <chrono>
#include <memory>
#include <thread>

#include <aurore/cadran/ui/cadran_kit.hpp>
#include <aurore/cadran/util/text.hpp>

#include "ui/ui.hpp"
#include "util/github_auth.hpp"
#include "util/klog.hpp"

using namespace aurore::literals;

namespace github_login_flow
{

namespace
{
bool s_busy = false;   // one sign-in at a time

// The code, the address and its QR code, until GitHub answers or the
// developer cancels.
void show_code(const github_auth::DeviceCode& code, std::function<void()> done)
{
    auto cancelled = std::make_shared<std::atomic<bool>>(false);
    klog::debug("github", "device code shown: expires in {} s, poll every {} s", code.expires_in, code.interval);

    // The code to type in the display face, large, its address's QR code
    // beside it to open the page from a phone.
    auto* row = new aurore::Box(aurore::Axis::ROW);
    row->setAlignItems(aurore::AlignItems::CENTER);
    row->setJustifyContent(aurore::JustifyContent::CENTER);
    aurore::Label* user_code = cadran::kit::display(code.user_code, 44);
    user_code->setMarginRight(32);
    row->addView(user_code);
    row->addView(cadran::kit::qr(code.verification_uri, 200, "", kit_text::str("github/code_note"), 260));
    auto* dialog = ui::dialog(kit_text::str("github/code_body", text::short_url(code.verification_uri)), row);
    ui::add_cancel(dialog, [cancelled]() { *cancelled = true; });
    dialog->open();

    // Polls for up to 15 minutes: on its own thread, not holding up the play
    // log, the game icons and the rest of aurore::async's single queue.
    ui::in_background("GitHub sign-in", [code, cancelled, dialog, done]() {
        int interval = code.interval;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(code.expires_in);
        github_auth::Poll result = github_auth::Poll::Expired;
        std::string token, error;
        while (!*cancelled && !ui::quitting() && std::chrono::steady_clock::now() < deadline) {
            for (int s = 0; s < interval * 10 && !*cancelled && !ui::quitting(); s++)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (*cancelled || ui::quitting()) break;
            result = github_auth::poll(code, &token, &error);
            klog::verbose("github", "poll: {}", result == github_auth::Poll::Pending    ? "pending"
                                                : result == github_auth::Poll::SlowDown ? "slow down"
                                                : result == github_auth::Poll::Token    ? "token received"
                                                : result == github_auth::Poll::Denied   ? "denied"
                                                : result == github_auth::Poll::Expired  ? "expired"
                                                                                        : "failed");
            if (result == github_auth::Poll::SlowDown) {
                klog::debug("github", "poll interval {} s -> {} s", interval, interval + 5);
                interval += 5;
            }
            else if (result != github_auth::Poll::Pending) break;
        }
        aurore::sync([result, token, error, cancelled, dialog, done]() {
            s_busy = false;
            if (*cancelled) {
                klog::info("github", "sign-in cancelled");
                return;   // the dialog is already closed
            }
            *cancelled = true;
            dialog->close();
            std::string err = error;
            switch (result) {
                case github_auth::Poll::Token:
                    if (github_auth::save_token(token, &err)) {
                        klog::info("github", "signed in, token kept");
                        ui::notify(kit_text::str("github/signed_in"));
                        if (done) done();
                    } else {
                        klog::error("github", "token not kept: {}", err);
                        ui::error(kit_text::str("github/failed", err));
                    }
                    break;
                case github_auth::Poll::Denied:
                    klog::info("github", "sign-in denied on GitHub");
                    ui::info(kit_text::str("github/denied"));
                    break;
                case github_auth::Poll::Failed:
                    klog::warn("github", "sign-in failed: {}", err);
                    ui::error(kit_text::str("github/failed", err));
                    break;
                default:   // expired (or still pending at the deadline)
                    klog::info("github", "sign-in expired");
                    ui::error(kit_text::str("github/expired"));
                    break;
            }
        });
    });
}
}   // namespace

void sign_in(std::function<void()> done)
{
    if (s_busy) {
        klog::debug("github", "sign-in already under way");
        return;
    }
    s_busy = true;
    klog::info("github", "sign-in started");
    ui::notify(kit_text::str("github/starting"));
    ui::in_background("GitHub sign-in", [done]() {
        github_auth::DeviceCode code;
        std::string err;
        const bool ok = github_auth::start(&code, &err);
        aurore::sync([ok, code, err, done]() {
            if (!ok) {
                klog::warn("github", "device code not obtained: {}", err);
                s_busy = false;
                ui::error(kit_text::str("github/failed", err));
                return;
            }
            show_code(code, done);   // s_busy until it ends
        });
    });
}

void open(std::function<void()> done)
{
    if (github_auth::token().empty()) {
        sign_in(done);
        return;
    }
    ui::confirm(kit_text::str("github/sign_out_body"), kit_text::str("github/sign_out"), [done]() {
        github_auth::forget_token();
        klog::info("github", "signed out, token forgotten");
        ui::notify(kit_text::str("github/signed_out"));
        if (done) done();
    }, nullptr, true);
}

}   // namespace github_login_flow

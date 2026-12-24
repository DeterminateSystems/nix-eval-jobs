#pragma once
///@file

#include <exception>
#include <nix/util/error.hh>
#include <nix/util/logging.hh>
#include <nix/util/types.hh>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

/* Wraps the worker's logger to record `builtins.warn` and
   `builtins.trace` messages of the attribute currently being evaluated,
   so the collector can attach them to that attribute's JSON line.
   Everything is still forwarded to stderr unchanged. */
class EvalLogCapture : public nix::Logger {
  public:
    struct Logs {
        std::vector<std::string> warnings;
        std::vector<std::string> traces;
        bool operator==(const Logs &) const = default;
    };

    explicit EvalLogCapture(nix::Logger *inner);

    /* Install as nix::logger and return a handle for take(). */
    static auto install() -> EvalLogCapture &;

    auto take() -> Logs;

    void stop() override { inner->stop(); }
    void flush() override { inner->flush(); }
    void pause() override { inner->pause(); }
    void resume() override { inner->resume(); }
    auto isVerbose() -> bool override { return inner->isVerbose(); }
    void log(nix::Verbosity lvl, std::string_view msg) noexcept override;
    void logEI(const nix::ErrorInfo &info) noexcept override;
    void printException(const std::exception_ptr &ex,
                        std::string_view programName) noexcept override {
        inner->printException(ex, programName);
    }
    void warn(const std::string &msg) noexcept override;
    void startActivity(nix::ActivityId act, nix::Verbosity lvl,
                       nix::ActivityType type, const std::string &text,
                       std::span<const Field> fields,
                       nix::ActivityId parent) noexcept override {
        inner->startActivity(act, lvl, type, text, fields, parent);
    }
    void startActivity(nix::ActivityId act, nix::Verbosity lvl,
                       std::string_view name, Metadata metadata,
                       std::string_view text,
                       nix::ActivityId parent) noexcept override {
        inner->startActivity(act, lvl, name, metadata, text, parent);
    }
    void stopActivity(nix::ActivityId act) noexcept override {
        inner->stopActivity(act);
    }
    void result(nix::ActivityId act, nix::ResultType type,
                std::span<const Field> fields) noexcept override {
        inner->result(act, type, fields);
    }
    void result(nix::ActivityId act, Metadata fields) noexcept override {
        inner->result(act, fields);
    }
    auto getTraceContext(nix::ActivityId act) -> nix::Headers override {
        return inner->getTraceContext(act);
    }
    void writeToStdout(std::string_view data) override {
        inner->writeToStdout(data);
    }
    auto ask(std::string_view msg) -> std::optional<char> override {
        return inner->ask(msg);
    }
    void setPrintBuildLogs(bool on) override { inner->setPrintBuildLogs(on); }

  private:
    nix::Logger *inner;
    Logs logs;
};

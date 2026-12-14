#include "ewpresenter/receiver_presenter.h"
#include "ewpresenter/formatter.h"
#include "libew/receiver/receiver.h"
#include "ewpresenter/validation.h"
#include <algorithm>
#include <iterator>

namespace ewpresenter {

ReceiverPresenter::ReceiverPresenter() noexcept { recompute(); }

void ReceiverPresenter::set_bandwidth(double mhz) noexcept {
    update_field(mhz, bandwidth_mhz_, bandwidth_err_, validate_positive_bounded(mhz, 0.001, 10000.0));
}
void ReceiverPresenter::set_noise_figure(double db) noexcept {
    update_field(db, noise_figure_db_, noise_figure_err_, validate_bounds(db, 0.0, 30.0));
}
void ReceiverPresenter::set_required_snr(double db) noexcept {
    update_field(db, required_snr_db_, required_snr_err_, validate_bounds(db, -20.0, 50.0));
}
// Error for one stage. Bounded so the Friis cascade stays finite: unbounded
// NF or gain overflows pow(10, x/10) past about ±3080 dB.
static FieldError stage_error(const ReceiverPresenter::StageInput& s) noexcept {
    using RP = ReceiverPresenter;
    if (!is_finite(s.noise_figure_db))        return FieldError::not_finite;
    if (s.noise_figure_db < RP::kStageNfMin)  return FieldError::invalid_negative;
    if (s.noise_figure_db > RP::kStageNfMax)  return FieldError::above_maximum;
    return validate_bounds(s.gain_db, RP::kStageGainMin, RP::kStageGainMax);
}

// First error in the chain, or none.
static FieldError chain_error(const std::vector<ReceiverPresenter::StageInput>& stages) noexcept {
    for (const auto& s : stages)
        if (const FieldError e = stage_error(s); e != FieldError::none) return e;
    return FieldError::none;
}

void ReceiverPresenter::set_stages(std::vector<StageInput> new_stages) noexcept {
    if (new_stages.size() > kMaxStages) new_stages.resize(kMaxStages);
    stages_ = std::move(new_stages);
    stage_nf_err_ = chain_error(stages_);
    recompute(); fire();
}
bool ReceiverPresenter::try_set_stage(std::size_t index, StageInput stage) noexcept {
    if (index >= stages_.size()) return false;
    stages_[index] = stage;
    stage_nf_err_ = chain_error(stages_);
    recompute(); fire();
    return true;
}
void ReceiverPresenter::set_stage(std::size_t index, StageInput stage) noexcept {
    [[maybe_unused]] bool ok = try_set_stage(index, stage);
}
void ReceiverPresenter::set_second_order_ip(double dbm) noexcept {
    update_field(dbm, second_order_ip_dbm_, second_order_ip_err_, validate_bounds(dbm, -50.0, 100.0));
}
void ReceiverPresenter::set_third_order_ip(double dbm) noexcept {
    update_field(dbm, third_order_ip_dbm_, third_order_ip_err_, validate_bounds(dbm, -50.0, 100.0));
}
void ReceiverPresenter::set_adc_bits(int bits) noexcept {
    adc_bits_ = bits;
    adc_bits_err_ = validate_bounds(static_cast<double>(bits), 1.0, 64.0);
    recompute(); fire();
}

void ReceiverPresenter::recompute() noexcept {
    output_.valid = (bandwidth_err_       == FieldError::none &&
                     noise_figure_err_    == FieldError::none &&
                     required_snr_err_    == FieldError::none &&
                     second_order_ip_err_ == FieldError::none &&
                     third_order_ip_err_  == FieldError::none &&
                     adc_bits_err_        == FieldError::none &&
                     stage_nf_err_        == FieldError::none);

    if (!output_.valid) {
        output_.sensitivity_str       = kDash;
        output_.cascaded_nf_str       = kDash;
        output_.sfdr2_str             = kDash;
        output_.sfdr3_str             = kDash;
        output_.digital_dr_str        = kDash;
        output_.digital_sqnr_str      = kDash;
        output_.system_noise_temp_str = kDash;
        output_.system_nf_str         = kDash;
        return;
    }

    using namespace libew::units;
    using namespace libew::receiver;

    // Cascaded NF from stage chain
    if (!stages_.empty()) {
        std::vector<Stage> chain;
        chain.reserve(stages_.size());
        std::transform(stages_.cbegin(), stages_.cend(), std::back_inserter(chain),
            [](const StageInput& s) -> Stage { return {Db{s.noise_figure_db}, Db{s.gain_db}}; });
        output_.cascaded_nf = cascaded_noise_figure(std::span<const Stage>{chain});
    } else {
        output_.cascaded_nf = Db{noise_figure_db_};
    }

    // Sensitivity: use the cascaded NF from the stage chain when one is defined,
    // since it reflects the actual system noise contribution. Manual NF is only
    // a fallback when no stages are present.
    const double effective_nf = stages_.empty() ? noise_figure_db_ : output_.cascaded_nf.value;
    output_.sensitivity = system_sensitivity(
        Mhz{bandwidth_mhz_}, Db{effective_nf}, Db{required_snr_db_});

    // SFDR
    const Dbm sens = output_.sensitivity;
    output_.sfdr_second_order = analog_sfdr_second_order(sens, Dbm{second_order_ip_dbm_});
    output_.sfdr_third_order  = analog_sfdr_third_order(sens,  Dbm{third_order_ip_dbm_});

    // Digital DR
    output_.digital_dr   = digital_dynamic_range(adc_bits_);
    output_.digital_sqnr = digital_sqnr(adc_bits_);

    // System noise temperature and equivalent NF derived from the cascaded Friis result,
    // not the raw input NF (which would be a trivial identity round-trip).
    output_.system_noise_temp = libew::receiver::noise_temp_from_nf(output_.cascaded_nf);
    output_.system_nf         = libew::receiver::nf_from_noise_temp(output_.system_noise_temp);

    output_.sensitivity_str       = format_dbm(output_.sensitivity);
    output_.cascaded_nf_str       = format_db(output_.cascaded_nf);
    output_.sfdr2_str             = format_db(output_.sfdr_second_order);
    output_.sfdr3_str             = format_db(output_.sfdr_third_order);
    output_.digital_dr_str        = format_db(output_.digital_dr);
    output_.digital_sqnr_str      = format_db(output_.digital_sqnr);
    output_.system_noise_temp_str = format_kelvin(output_.system_noise_temp);
    output_.system_nf_str         = format_db(output_.system_nf);
}

void ReceiverPresenter::fire() noexcept {
    if (on_change_) on_change_(output_);
}

} // namespace ewpresenter

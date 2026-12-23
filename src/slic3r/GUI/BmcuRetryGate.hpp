#ifndef slic3r_GUI_BmcuRetryGate_hpp_
#define slic3r_GUI_BmcuRetryGate_hpp_

#include <chrono>
#include <string>

namespace Slic3r { namespace GUI {

/* BMCU: decide se o reenvio automatico (050x-409D) ainda pode acontecer.
   Usar so na thread da UI. */
class BmcuRetryGate
{
public:
    using clock = std::chrono::steady_clock;
    enum class Target { Same, Other, Unknown };

    static constexpr std::chrono::seconds valid_after_sent() { return std::chrono::seconds(120); }

    // Cada envio ganha um numero; pedido na fila de um envio antigo nao vale mais.
    unsigned arm(const std::string& dev_id)
    {
        m_armed        = !dev_id.empty();
        m_dev_id       = dev_id;
        m_has_deadline = false;
        return ++m_id;
    }

    // Reenvio: numero novo, mas mesma impressora e mesmo prazo. Se ele falhar com a
    // janela ja fechada, o prazo do ultimo envio concluido continua correndo.
    unsigned rearm() { return ++m_id; }

    void disarm()
    {
        m_armed        = false;
        m_has_deadline = false;
        m_dev_id.clear();
        ++m_id;
    }

    void sent(clock::time_point now)
    {
        if (!m_armed) { return; }
        m_has_deadline = true;
        m_deadline     = now + valid_after_sent();
    }

    bool allows(unsigned id, clock::time_point now) const { return id == m_id && active(now); }

    bool active(clock::time_point now) const { return m_armed && (!m_has_deadline || now < m_deadline); }

    // Unknown = nenhuma impressora selecionada agora (reconectando): esperar, nao enviar.
    Target target(const std::string& chosen_in_dialog, const std::string& selected_now) const
    {
        if (!m_armed || chosen_in_dialog != m_dev_id) { return Target::Other; }
        if (selected_now.empty()) { return Target::Unknown; }
        return selected_now == m_dev_id ? Target::Same : Target::Other;
    }

private:
    bool              m_armed{false};
    bool              m_has_deadline{false};
    unsigned          m_id{0};
    std::string       m_dev_id;
    clock::time_point m_deadline{};
};

}} // namespace Slic3r::GUI

#endif

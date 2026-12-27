#pragma once

#include <Geode/Geode.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace hive::i18n {

enum class Language : std::size_t {
    English,
    Portuguese,
    Spanish,
};

enum class Text : std::size_t {
    MenuSearch,
    CategoryHeader,
    CategoryOverview,
    CategoryIcons,
    CategoryEditor,
    CategoryFavorites,
    LanguageHeader,
    LanguageEnglish,
    LanguagePortuguese,
    LanguageSpanish,
    OptionIndividualTitle,
    OptionIndividualDescription,
    OptionLoadoutsTitle,
    OptionLoadoutsDescription,
    MenuNoResults,
    SingleIconTitle,
    ModeLabel,
    IconLabel,
    PrimaryColor,
    SecondaryColor,
    DefaultColors,
    Confirm,
    Cancel,
    ModeCube,
    ModeShip,
    ModeBall,
    ModeUfo,
    ModeWave,
    ModeRobot,
    ModeSpider,
    ModeSwing,
    ModeJetpack,
    UnknownIcon,
    ColorsByModeTitle,
    LoadoutTitle,
    LoadoutNamePlaceholder,
    NoSavedItems,
    ApplySelected,
    SaveColorPreset,
    SaveLoadout,
    InvalidColorPresetName,
    ColorPresetSaved,
    InvalidLoadoutName,
    LoadoutSaved,
    NoSavedPresetsOrLoadouts,
    ColorPresetApplied,
    InvalidColorPreset,
    InvalidLoadout,
    LoadoutAppliedUnavailable,
    LoadoutLabel,
    PresetLabel,
    DeleteLevels,
    DeleteLevelsTitle,
    DeleteNamePlaceholder,
    DeleteSavedCopies,
    DeleteCreatedLevels,
    DeleteFindMatches,
    DeleteRemoveMatches,
    DeleteChooseScope,
    DeleteEnterName,
    DeleteNoMatches,
    DeleteMatchesFound,
    DeleteConfirmTitle,
    DeleteConfirmMessage,
    DeleteCompleted,
    DeleteLocalOnly,
    DeleteExactMode,
    DeleteSimilarMode,
    DeleteSimilarResults,
    DeleteSimilarHint,
    DeleteSimilarFound,
    DeleteSimilarEmpty,
    DeleteSimilarSelection,
    DeleteSimilarNoSelection,
    DeleteSimilarConfirmMessage,
    OrganizerDifficulty,
    OrganizerDifficultyAny,
    OrganizerDifficultyEasy,
    OrganizerDifficultyNormal,
    OrganizerDifficultyHard,
    OrganizerDifficultyHarder,
    OrganizerDifficultyInsane,
    OrganizerDifficultyDemon,
    OrganizerDate,
    OrganizerDateAny,
    OrganizerDateLast7,
    OrganizerDateLast30,
    OrganizerDateOlder30,
    Contributions,
    Back,
    GlowColor,
    NotificationType,
    NotificationPrivateMessage,
    NotificationFriendRequest,
    NotificationGroupMessage,
    NotificationGroupInvitation,
    NotificationSummaryTitle,
    NotificationSummaryDetail,
    NotificationGenericDetail,
    NotificationTestTitle,
    NotificationTestDetail,
    MenuSubtitle,
    LanguageDescription,
    ContributionsDescription,
    ContributorRole,
    BackupExport,
    BackupExportDescription,
    BackupRestore,
    BackupRestoreDescription,
    BackupConfirm,
    BackupConfirmMessage,
    BackupRestored,
    BackupInvalid,
    Diagnostics,
    DiagnosticsDescription,
    Count,
};

inline constexpr std::array<std::array<std::string_view, 3>, static_cast<std::size_t>(Text::Count)> kTranslations{{
    {"Search options", "Buscar opcoes", "Buscar opciones"},
    {"CATEGORIES", "CATEGORIAS", "CATEGORIAS"},
    {"OVERVIEW", "VISAO GERAL", "GENERAL"},
    {"ICONS", "ICONES", "ICONOS"},
    {"EDITOR", "EDITOR", "EDITOR"},
    {"FAVORITES", "FAVORITOS", "FAVORITOS"},
    {"LANGUAGE", "IDIOMA", "IDIOMA"},
    {"English", "Ingles", "Ingles"},
    {"Portuguese", "Portugues", "Portugues"},
    {"Spanish", "Espanhol", "Español"},
    {"Change icon color", "Mudar cor do icone", "Cambiar color del icono"},
    {"Unique color for this mode and icon ID.", "Cor exclusiva para este modo e ID de icone.", "Color exclusiva para este modo e ID de icono."},
    {"Presets and loadouts", "Presets e loadouts", "Presets y loadouts"},
    {"Save and reapply icons and color combinations.", "Salve e reaplique icones e combinacoes de cores.", "Guarda y reaplica iconos y combinaciones de colores."},
    {"No options found", "Nenhuma opcao encontrada", "No se encontraron opciones"},
    {"Single icon", "Icone individual", "Icono individual"},
    {"Mode", "Modo", "Modo"},
    {"Icon", "Icone", "Icono"},
    {"Primary color", "Cor primaria", "Color primaria"},
    {"Secondary color", "Cor secundaria", "Color secundaria"},
    {"Use default colors", "Usar cores padrao", "Usar colores predeterminados"},
    {"Confirm", "Confirmar", "Confirmar"},
    {"Cancel", "Cancelar", "Cancelar"},
    {"Cube", "Cubo", "Cubo"},
    {"Ship", "Nave", "Nave"},
    {"Ball", "Bola", "Bola"},
    {"UFO", "UFO", "OVNI"},
    {"Wave", "Onda", "Onda"},
    {"Robot", "Robo", "Robot"},
    {"Spider", "Aranha", "Araña"},
    {"Swing", "Swing", "Swing"},
    {"Jetpack", "Jetpack", "Jetpack"},
    {"Icon", "Icone", "Icono"},
    {"Colors by mode", "Cores por modo", "Colores por modo"},
    {"Presets and loadouts", "Presets e loadouts", "Presets y loadouts"},
    {"Preset or loadout name", "Nome do preset ou loadout", "Nombre del preset o loadout"},
    {"No saved items", "Nenhum item salvo", "No hay elementos guardados"},
    {"Apply selected", "Aplicar selecionado", "Aplicar seleccionado"},
    {"Save color preset", "Salvar preset de cores", "Guardar preset de colores"},
    {"Save loadout", "Salvar loadout", "Guardar loadout"},
    {"Name is empty or the presets archive is invalid.", "Nome vazio ou arquivo de presets invalido.", "El nombre esta vacio o el archivo de presets no es valido."},
    {"Color preset saved.", "Preset de cores salvo.", "Preset de colores guardado."},
    {"Name is empty or the loadouts archive is invalid.", "Nome vazio ou arquivo de loadouts invalido.", "El nombre esta vacio o el archivo de loadouts no es valido."},
    {"Loadout saved.", "Loadout salvo.", "Loadout guardado."},
    {"No saved preset or loadout.", "Nenhum preset ou loadout salvo.", "No hay presets ni loadouts guardados."},
    {"Color preset applied.", "Preset de cores aplicado.", "Preset de colores aplicado."},
    {"Color preset is invalid or unavailable.", "Preset de cores invalido ou indisponivel.", "El preset de colores no es valido o no esta disponible."},
    {"Loadout is invalid or unavailable.", "Loadout invalido ou indisponivel.", "El loadout no es valido o no esta disponible."},
    {"Loadout applied; {} unavailable icons were skipped.", "Loadout aplicado; {} icones indisponiveis foram ignorados.", "Loadout aplicado; se omitieron {} iconos no disponibles."},
    {"Loadout", "Loadout", "Loadout"},
    {"Preset", "Preset", "Preset"},
    {"Local level organizer", "Organizador de niveis locais", "Organizador de niveles locales"},
    {"Organize local levels", "Organizar niveis locais", "Organizar niveles locales"},
    {"Exact level name", "Nome exato do nivel", "Nombre exacto del nivel"},
    {"Saved copies", "Copias salvas", "Copias guardadas"},
    {"Created levels", "Niveis criados", "Niveles creados"},
    {"Find matches", "Buscar correspondencias", "Buscar coincidencias"},
    {"Delete matches", "Apagar correspondencias", "Eliminar coincidencias"},
    {"Select at least one group.", "Selecione pelo menos um grupo.", "Selecciona al menos un grupo."},
    {"Enter a level name first.", "Digite o nome de um nivel.", "Escribe primero el nombre de un nivel."},
    {"No exact local matches found.", "Nenhuma correspondencia local exata.", "No hay coincidencias locales exactas."},
    {"Exact matches — saved: {}, created: {}.", "Correspondencias exatas — salvos: {}, criados: {}.", "Coincidencias exactas — guardados: {}, creados: {}."},
    {"Confirm deletion", "Confirmar exclusao", "Confirmar eliminacion"},
    {"Delete {} local level(s) named '{}'? This cannot be undone. Online levels are not affected.", "Apagar {} nivel(is) local(is) com o nome '{}'? Isso nao pode ser desfeito. Niveis online nao serao afetados.", "Eliminar {} nivel(es) local(es) llamado(s) '{}'? No se puede deshacer. Los niveles en linea no se afectan."},
    {"Deleted {} local level(s).", "{} nivel(is) local(is) apagado(s).", "Se eliminaron {} nivel(es) local(es)."},
    {"Only local copies and editor levels are affected; published levels stay online.", "So copias locais e niveis do editor serao afetados; niveis publicados continuam online.", "Solo se afectan copias locales y niveles del editor; los publicados siguen en linea."},
    {"Exact name", "Nome exato", "Nombre exacto"},
    {"Similar names", "Nomes parecidos", "Nombres similares"},
    {"Similar level names", "Nomes de niveis parecidos", "Nombres de niveles similares"},
    {"Select the similar names you want to delete.", "Selecione os nomes parecidos que deseja apagar.", "Selecciona los nombres similares que quieres eliminar."},
    {"Found {} similar names.", "Encontrados {} nomes parecidos.", "Se encontraron {} nombres similares."},
    {"No similar local names found.", "Nenhum nome local parecido encontrado.", "No se encontraron nombres locales similares."},
    {"{} name(s) selected — {} level(s).", "{} nome(s) selecionado(s) — {} nivel(is).", "{} nombre(s) seleccionado(s) — {} nivel(es)."},
    {"Select at least one similar name.", "Selecione pelo menos um nome parecido.", "Selecciona al menos un nombre similar."},
    {"Delete {} local level(s) matching {} selected name(s)? This cannot be undone. Online levels are not affected.", "Apagar {} nivel(is) local(is) de {} nome(s) selecionado(s)? Isso nao pode ser desfeito. Niveis online nao serao afetados.", "Eliminar {} nivel(es) local(es) de {} nombre(s) seleccionado(s)? No se puede deshacer. Los niveles en linea no se afectan."},
    {"Difficulty", "Dificuldade", "Dificultad"},
    {"Any", "Qualquer", "Cualquiera"},
    {"Easy", "Facil", "Facil"},
    {"Normal", "Normal", "Normal"},
    {"Hard", "Dificil", "Dificil"},
    {"Harder", "Mais dificil", "Mas dificil"},
    {"Insane", "Insano", "Insano"},
    {"Demon", "Demon", "Demon"},
    {"Date", "Data", "Fecha"},
    {"Any date", "Qualquer data", "Cualquier fecha"},
    {"Last 7 days", "Ultimos 7 dias", "Ultimos 7 dias"},
    {"Last 30 days", "Ultimos 30 dias", "Ultimos 30 dias"},
    {"Older than 30 days", "Mais de 30 dias", "Mas de 30 dias"},
    {"Contributions", "Contribuicoes", "Contribuciones"},
    {"Back", "Voltar", "Volver"},
    {"Glow", "Brilho", "Resplandor"},
    {"Notification", "Notificacao", "Notificacion"},
    {"Private message", "Mensagem privada", "Mensaje privado"},
    {"Friend request", "Pedido de amizade", "Solicitud de amistad"},
    {"Group message", "Mensagem de grupo", "Mensaje de grupo"},
    {"Group invitation", "Convite de grupo", "Invitacion a grupo"},
    {"Social activity", "Atividade social", "Actividad social"},
    {"You have {} pending social items.", "Voce tem {} atividade(s) social(is) pendente(s).", "Tienes {} actividad(es) social(es) pendiente(s)."},
    {"New social activity.", "Nova atividade social.", "Nueva actividad social."},
    {"Test notification", "Testar notificacao", "Probar notificacion"},
    {"This is a test notification. The badge count will not change.", "Esta e uma notificacao de teste. A contagem nao sera alterada.", "Esta es una notificacion de prueba. El contador no cambiara."},
    {"TOOLS FOR YOUR WORKFLOW", "FERRAMENTAS PARA SEU FLUXO", "HERRAMIENTAS PARA TU FLUJO"},
    {"Choose the interface language.", "Escolha o idioma da interface.", "Elige el idioma de la interfaz."},
    {"People who help build Hive.", "Pessoas que ajudam a construir Hive.", "Personas que ayudan a crear Hive."},
    {"COMMUNITY CONTRIBUTOR", "COLABORADOR DA COMUNIDADE", "COLABORADOR DE LA COMUNIDAD"},
    {"Export backup", "Exportar backup", "Exportar copia"},
    {"Save settings, icon colors, and loadouts to a JSON file.", "Salve configuracoes, cores e loadouts em um arquivo JSON.", "Guarda ajustes, colores y loadouts en un archivo JSON."},
    {"Restore backup", "Restaurar backup", "Restaurar copia"},
    {"Restore saved Hive data; current data will be replaced.", "Restaura os dados Hive; os atuais serao substituidos.", "Restaura los datos Hive; los actuales seran reemplazados."},
    {"Confirm restore", "Confirmar restauracao", "Confirmar restauracion"},
    {"Restore from {}? Current Hive data will be replaced.", "Restaurar de {}? Os dados Hive atuais serao substituidos.", "Restaurar desde {}? Los datos Hive actuales seran reemplazados."},
    {"Backup restored. Restart the game to apply restored settings.", "Backup restaurado. Reinicie o jogo para aplicar as configuracoes.", "Copia restaurada. Reinicia el juego para aplicar los ajustes."},
    {"Backup is missing or invalid; no data was restored.", "Backup ausente ou invalido; nenhum dado foi restaurado.", "La copia falta o no es valida; no se restauraron datos."},
    {"Diagnostics", "Diagnostico", "Diagnostico"},
    {"Show mod, API, display, and accessibility status.", "Mostra o estado do mod, API, tela e acessibilidade.", "Muestra el estado del mod, API, pantalla y accesibilidad."},
}};

inline Language currentLanguage() {
    auto value = geode::Mod::get()->getSettingValue<std::string>("language");
    if (value == "Portugues") return Language::Portuguese;
    if (value == "Español") return Language::Spanish;
    return Language::English;
}

inline std::string_view text(Text key, Language language) {
    auto index = static_cast<std::size_t>(key);
    auto languageIndex = static_cast<std::size_t>(language);
    if (index >= kTranslations.size() || languageIndex >= 3) {
        return {};
    }
    return kTranslations[index][languageIndex];
}

inline std::string_view text(Text key) {
    return text(key, currentLanguage());
}

inline std::string_view languageName(Language language, Language displayLanguage) {
    switch (language) {
        case Language::English: return text(Text::LanguageEnglish, displayLanguage);
        case Language::Portuguese: return text(Text::LanguagePortuguese, displayLanguage);
        case Language::Spanish: return text(Text::LanguageSpanish, displayLanguage);
    }
    return text(Text::LanguageEnglish, displayLanguage);
}

inline std::string_view settingValue(Language language) {
    switch (language) {
        case Language::English: return "English";
        case Language::Portuguese: return "Portugues";
        case Language::Spanish: return "Español";
    }
    return "English";
}

inline std::string_view modeName(int mode, Language language) {
    static constexpr std::array modes{
        Text::ModeCube,
        Text::ModeShip,
        Text::ModeBall,
        Text::ModeUfo,
        Text::ModeWave,
        Text::ModeRobot,
        Text::ModeSpider,
        Text::ModeSwing,
        Text::ModeJetpack,
    };
    if (mode < 0 || static_cast<std::size_t>(mode) >= modes.size()) {
        return text(Text::UnknownIcon, language);
    }
    return text(modes[static_cast<std::size_t>(mode)], language);
}

}
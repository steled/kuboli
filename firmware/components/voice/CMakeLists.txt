# The voice trial (ADR 0029): code only with the microphone on; otherwise an empty component.
# Requirements are expanded before Kconfig is read, so they stay unconditional; esp-sr comes in
# through idf_component.yml, only when CONFIG_KUBOLI_MICROPHONE is set.
set(srcs "")
if(CONFIG_KUBOLI_MICROPHONE)
    set(srcs "voice.c")
endif()
idf_component_register(SRCS ${srcs} INCLUDE_DIRS "include" REQUIRES board esp_pm freertos)
if(CONFIG_KUBOLI_MICROPHONE)
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
endif()

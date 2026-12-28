// The interface kit in C++ (U2-U3). See LethesUi.h.
#include "LethesUi.h"

#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Dom/JsonObject.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "UObject/Package.h"

namespace LethesUi
{
	// Every piece of game/Fuentes/Interfaz/manifiesto.json but the cursors: name, "tamano", "dibujo" and "margen"
	// (left, top, right, bottom). tools/validar_unreal.py checks each row against the manifest.
	constexpr FPiece Pieces[] = {
		{TEXT("barra_arriba"), 1600, 66, EDraw::Image, 0, 0, 0, 0},
		{TEXT("barra_arriba_izq"), 96, 66, EDraw::Image, 0, 0, 0, 0},
		{TEXT("barra_arriba_der"), 96, 66, EDraw::Image, 0, 0, 0, 0},
		{TEXT("barra_arriba_junta"), 18, 66, EDraw::Image, 0, 0, 0, 0},
		{TEXT("barra_arriba_tramo"), 512, 66, EDraw::TileX, 0, 0, 0, 0},
		{TEXT("panel_cristal"), 96, 96, EDraw::Box, 24, 24, 24, 24},
		{TEXT("cristal_simple"), 64, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("sombra_panel"), 96, 96, EDraw::Box, 30, 30, 30, 30},
		{TEXT("marco_papel"), 128, 128, EDraw::Border, 34, 34, 34, 34},
		{TEXT("papel_grano"), 256, 256, EDraw::TileBoth, 0, 0, 0, 0},
		{TEXT("sogueado_tinta"), 12, 14, EDraw::TileX, 0, 0, 0, 0},
		{TEXT("sogueado_crema"), 12, 14, EDraw::TileX, 0, 0, 0, 0},
		{TEXT("granulado_tinta"), 9, 4, EDraw::TileX, 0, 0, 0, 0},
		{TEXT("granulado_crema"), 9, 4, EDraw::TileX, 0, 0, 0, 0},
		{TEXT("boton_principal_normal"), 128, 48, EDraw::Box, 26, 22, 26, 22},
		{TEXT("boton_principal_encima"), 128, 48, EDraw::Box, 26, 22, 26, 22},
		{TEXT("boton_principal_pulsado"), 128, 48, EDraw::Box, 26, 22, 26, 22},
		{TEXT("boton_principal_apagado"), 128, 48, EDraw::Box, 26, 22, 26, 22},
		{TEXT("boton_secundario_normal"), 128, 48, EDraw::Box, 26, 22, 26, 22},
		{TEXT("boton_secundario_encima"), 128, 48, EDraw::Box, 26, 22, 26, 22},
		{TEXT("boton_secundario_pulsado"), 128, 48, EDraw::Box, 26, 22, 26, 22},
		{TEXT("boton_secundario_apagado"), 128, 48, EDraw::Box, 26, 22, 26, 22},
		{TEXT("boton_cinta_normal"), 128, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("boton_cinta_encima"), 128, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("boton_cinta_pulsado"), 128, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("boton_cinta_apagado"), 128, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("boton_cinta_principal_normal"), 128, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("boton_cinta_principal_encima"), 128, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("boton_cinta_principal_pulsado"), 128, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("boton_cinta_principal_apagado"), 128, 48, EDraw::Box, 12, 12, 12, 12},
		{TEXT("boton_abajo_normal"), 160, 60, EDraw::Box, 40, 22, 40, 22},
		{TEXT("boton_abajo_encima"), 160, 60, EDraw::Box, 40, 22, 40, 22},
		{TEXT("boton_abajo_pulsado"), 160, 60, EDraw::Box, 40, 22, 40, 22},
		{TEXT("boton_abajo_apagado"), 160, 60, EDraw::Box, 40, 22, 40, 22},
		{TEXT("boton_velocidad_normal"), 36, 32, EDraw::Box, 8, 8, 8, 8},
		{TEXT("boton_velocidad_encima"), 36, 32, EDraw::Box, 8, 8, 8, 8},
		{TEXT("boton_velocidad_pulsado"), 36, 32, EDraw::Box, 8, 8, 8, 8},
		{TEXT("boton_velocidad_activo"), 36, 32, EDraw::Box, 8, 8, 8, 8},
		{TEXT("boton_velocidad_apagado"), 36, 32, EDraw::Box, 8, 8, 8, 8},
		{TEXT("ficha_retrato_aro"), 108, 108, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ficha_cara_aro"), 52, 52, EDraw::Image, 0, 0, 0, 0},
		{TEXT("aviso_aro"), 64, 64, EDraw::Image, 0, 0, 0, 0},
		{TEXT("aviso_aro_pide"), 96, 96, EDraw::Image, 0, 0, 0, 0},
		{TEXT("mascara_circulo"), 64, 64, EDraw::Image, 0, 0, 0, 0},
		{TEXT("casilla_vacia"), 14, 14, EDraw::Image, 0, 0, 0, 0},
		{TEXT("casilla_a_medias"), 14, 14, EDraw::Image, 0, 0, 0, 0},
		{TEXT("casilla_hecha"), 14, 14, EDraw::Image, 0, 0, 0, 0},
		{TEXT("casilla_hoy"), 14, 14, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ficha_miniatura_marco"), 64, 64, EDraw::Border, 8, 8, 8, 8},
		{TEXT("sello_certeza"), 64, 28, EDraw::Box, 22, 8, 8, 8},
		{TEXT("pestana_activa"), 32, 10, EDraw::Box, 3, 0, 3, 0},
		{TEXT("medidor_fondo"), 64, 12, EDraw::Box, 6, 6, 6, 6},
		{TEXT("medidor_relleno"), 64, 12, EDraw::Box, 6, 6, 6, 6},
		{TEXT("medidor_marca"), 6, 22, EDraw::Image, 0, 0, 0, 0},
		{TEXT("medidor_marca_margen"), 6, 22, EDraw::Image, 0, 0, 0, 0},
		{TEXT("aviso_fondo"), 512, 96, EDraw::Image, 0, 0, 0, 0},
		{TEXT("aviso_filo_pide"), 6, 64, EDraw::Box, 0, 6, 0, 6},
		{TEXT("rueda_fondo"), 520, 520, EDraw::Image, 0, 0, 0, 0},
		{TEXT("rueda_sector_normal"), 520, 520, EDraw::Image, 0, 0, 0, 0},
		{TEXT("rueda_sector_encima"), 520, 520, EDraw::Image, 0, 0, 0, 0},
		{TEXT("rueda_sector_pulsado"), 520, 520, EDraw::Image, 0, 0, 0, 0},
		{TEXT("rueda_sector_apagado"), 520, 520, EDraw::Image, 0, 0, 0, 0},
		{TEXT("semaforo_verde_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("semaforo_ambar_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("semaforo_rojo_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("semaforo_nocuenta_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("semaforo_verde_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("semaforo_ambar_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("semaforo_rojo_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("semaforo_nocuenta_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_escasez_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_escasez_dudoso_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_justo_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_justo_dudoso_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_suficiente_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_suficiente_dudoso_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_ano_malo_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_ano_malo_dudoso_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_sobra_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_sobra_dudoso_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_sin_16"), 16, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_escasez_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_escasez_dudoso_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_justo_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_justo_dudoso_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_suficiente_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_suficiente_dudoso_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_ano_malo_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_ano_malo_dudoso_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_sobra_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_sobra_dudoso_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("estado_sin_28"), 28, 28, EDraw::Image, 0, 0, 0, 0},
		{TEXT("marca_siega"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("marca_siembra"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("marca_matanza"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("marca_se_va"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("marca_llega"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("marca_muerte"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("marca_hoy"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("filtro_normal"), 32, 24, EDraw::Box, 12, 11, 12, 11},
		{TEXT("filtro_encima"), 32, 24, EDraw::Box, 12, 11, 12, 11},
		{TEXT("filtro_activo"), 32, 24, EDraw::Box, 12, 11, 12, 11},
		{TEXT("miga_separador"), 12, 16, EDraw::Image, 0, 0, 0, 0},
		{TEXT("franja_prevision"), 8, 8, EDraw::TileBoth, 0, 0, 0, 0},
		{TEXT("tramo"), 12, 8, EDraw::Box, 2, 2, 2, 2},
		{TEXT("ic_estacion"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_estacion_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_tiempo"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_tiempo_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_comida"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_comida_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_gente"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_gente_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_prestigio"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_prestigio_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_confianza"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_confianza_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_defensa"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_defensa_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_animo"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_animo_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ob_oveja"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ob_oveja_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ob_grano"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ob_grano_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_lena"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_lena_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_piedra"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_piedra_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_bellota"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_bellota_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_pausa"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_pausa_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_v1"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_v1_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_v2"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_v2_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_v3"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_v3_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_v4"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_v4_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_castro"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_castro_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_asamblea"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_asamblea_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_zona"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_zona_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_cronica"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_cronica_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_mapa"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_mapa_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_llevar"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_llevar_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_codice"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_codice_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_capas"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_capas_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_tarea"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_tarea_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_hablar"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_hablar_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_otra"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_otra_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_subir"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_subir_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_llevas"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_llevas_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_dormir"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_dormir_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ir"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ir_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ayuda_llano"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ayuda_llano_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ayuda_abrigo"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ayuda_abrigo_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ayuda_agua"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ayuda_agua_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ayuda_piedra"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_ayuda_piedra_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		// The decision cards (decision 0098, ADR 0099; docs/arte/tarjetas-unreal.md 7).
		{TEXT("tarjeta_marco"), 112, 112, EDraw::Box, 28, 28, 28, 28},
		{TEXT("tarjeta_marco_saber"), 112, 112, EDraw::Box, 28, 28, 28, 28},
		{TEXT("boton_opcion_normal"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("boton_opcion_encima"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("boton_opcion_pulsado"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("boton_opcion_haran"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("boton_opcion_apagado"), 160, 88, EDraw::Box, 18, 18, 18, 18},
		{TEXT("ficha_icono_normal"), 64, 28, EDraw::Box, 14, 13, 14, 13},
		{TEXT("ficha_icono_encima"), 64, 28, EDraw::Box, 14, 13, 14, 13},
		{TEXT("ficha_icono_aviso"), 64, 28, EDraw::Box, 14, 13, 14, 13},
		{TEXT("cola_pestana_normal"), 64, 40, EDraw::Box, 16, 12, 6, 12},
		{TEXT("cola_pestana_encima"), 64, 40, EDraw::Box, 16, 12, 6, 12},
		{TEXT("cola_pestana_para"), 64, 40, EDraw::Box, 16, 12, 6, 12},
		{TEXT("cola_paso"), 48, 22, EDraw::Box, 11, 10, 11, 10},
		{TEXT("toca_marco"), 96, 64, EDraw::Box, 16, 16, 12, 16},
		{TEXT("boton_como_normal"), 64, 26, EDraw::Box, 12, 11, 12, 11},
		{TEXT("boton_como_encima"), 64, 26, EDraw::Box, 12, 11, 12, 11},
		{TEXT("boton_como_pulsado"), 64, 26, EDraw::Box, 12, 11, 12, 11},
		{TEXT("resalta_aro"), 96, 96, EDraw::Border, 32, 32, 32, 32},
		{TEXT("porque_encima"), 64, 30, EDraw::Box, 8, 8, 8, 8},
		{TEXT("porque_fondo"), 96, 64, EDraw::Box, 16, 16, 16, 16},
		{TEXT("ic_huellas"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_huellas_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_sin_huellas"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_sin_huellas_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_encabeza"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_encabeza_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_lluvia"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_lluvia_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_plazo"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_plazo_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_parientes"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_parientes_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_a_favor"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_a_favor_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_sitio"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_sitio_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_no_se_puede"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_no_se_puede_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_plegado"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_plegado_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_abierto"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_abierto_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_herida"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_herida_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_vigia"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_vigia_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_concordia"), 48, 48, EDraw::Image, 0, 0, 0, 0},
		{TEXT("ic_concordia_24"), 24, 24, EDraw::Image, 0, 0, 0, 0},
	};

	// The palette of the manifest ("paleta"), checked by tools/validar_unreal.py.
	struct FPaletteColor
	{
		const TCHAR* Name;
		uint32 Rgb;
	};
	constexpr FPaletteColor Palette[] = {
		{TEXT("texto"), 0xf1e7d3},
		{TEXT("texto_suave"), 0xcbbb9e},
		{TEXT("texto_apagado"), 0xa8987f},
		{TEXT("ocre"), 0xe6b46e},
		{TEXT("ambar"), 0xffc98a},
		{TEXT("brasa"), 0xe0742c},
		{TEXT("tinta_oscura"), 0x24170c},
		{TEXT("tinta_oscura2"), 0x432c17},
		{TEXT("papel"), 0xe8dbbb},
		{TEXT("papel_claro"), 0xefe4c6},
		{TEXT("tinta"), 0x2f2114},
		{TEXT("tinta_titulo"), 0x2a1b0e},
		{TEXT("tinta2"), 0x4b3823},
		{TEXT("almagre"), 0x7a2c0e},
		{TEXT("cinta"), 0x3a2513},
		{TEXT("crema"), 0xfbf4e6},
		{TEXT("sem_verde"), 0x9fd27f},
		{TEXT("sem_ambar"), 0xffc274},
		{TEXT("sem_rojo"), 0xff8f75},
		{TEXT("sem_nocuenta"), 0xb8ad9b},
		{TEXT("est_escasez"), 0xff7b63},
		{TEXT("est_justo"), 0xffa34f},
		{TEXT("est_suficiente"), 0xf0d06a},
		{TEXT("est_ano_malo"), 0x9fd27f},
		{TEXT("est_sobra"), 0x8fd6e4},
	};

	// The button families of the manifest: text (or icon) colour on and off ("apagado"), "relleno" and the
	// pressed shift of the text ("desplazar_texto" of "pulsado"). Checked by tools/validar_unreal.py.
	struct FButtonFamily
	{
		const TCHAR* Name;
		uint32 TextOn;
		uint32 TextOff;
		int32 Padding;
		int32 PressedX;
		int32 PressedY;
	};
	constexpr FButtonFamily ButtonFamilies[] = {
		{TEXT("boton_principal"), 0x24170c, 0x5a5043, 18, 0, 1},
		{TEXT("boton_secundario"), 0xf1e7d3, 0x8f826e, 18, 0, 1},
		{TEXT("boton_cinta"), 0x2a1b0e, 0x8a7b66, 14, 1, 1},
		{TEXT("boton_cinta_principal"), 0xf3e6cc, 0xcfc3ad, 14, 1, 1},
		{TEXT("boton_abajo"), 0xf1e7d3, 0xa8987f, 12, 0, 0},
		{TEXT("boton_velocidad"), 0xf1e7d3, 0x7d715f, 0, 0, 0},
		{TEXT("boton_opcion"), 0xf6ecd8, 0x8f826e, 14, 0, 1},
		{TEXT("boton_como"), 0xf1e7d3, 0xf1e7d3, 8, 0, 1},
	};

	// The fonts imported by tools/unreal/interfaz_importar.py (FONT_FILES) as font faces in /Game/Interfaz/Fuentes;
	// checked by tools/validar_unreal.py. EFont order.
	constexpr const TCHAR* FontFaces[] = {
		TEXT("MarcellusSC_Regular"),
		TEXT("AlegreyaSans_Regular"),
		TEXT("AlegreyaSans_Medium"),
		TEXT("AlegreyaSans_Italic"),
		TEXT("Alegreya_Variable"),
	};
}

namespace LethesUi
{
	namespace
	{
		// A character of the text's lines outside ASCII, by code (TEXT() stays ASCII: tools/validar_unreal.py).
		FString Ch(uint32 Code)
		{
			return FString::Chr(static_cast<TCHAR>(Code));
		}

		bool bToldKit = false;

		UTexture2D* LoadTexture(const TCHAR* Name)
		{
			// Loaded once and kept (132 small textures of the UI group, no mips): the brushes refer to them.
			static TMap<FString, UTexture2D*> Loaded;
			const FString Key(Name);
			if (UTexture2D* const* Found = Loaded.Find(Key))
			{
				return *Found;
			}
			const FString Path = FString::Printf(TEXT("/Game/Interfaz/Texturas/T_%s.T_%s"), Name, Name);
			UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (Texture != nullptr)
			{
				Texture->AddToRoot();
			}
			else if (!bToldKit)
			{
				bToldKit = true;
				UE_LOG(LogTemp, Warning, TEXT("Lethes: no %s: la interfaz sale con paneles lisos (tools/unreal/interfaz.ps1, docs/tareas-pc.md 3.26)"), *Path);
			}
			Loaded.Add(Key, Texture);
			return Texture;
		}

		struct FLabels
		{
			bool bLoaded = false;
			TMap<FString, FString> Words;
			TArray<FWheelSector> Wheel;
			TArray<FBottomButton> Buttons;
			TSet<FString> Told;
		};

		FLabels& Labels()
		{
			static FLabels Table;
			if (Table.bLoaded)
			{
				return Table;
			}
			Table.bLoaded = true;
			const FString Path = FPaths::Combine(FPaths::ProjectDir(), TEXT("Datos"), TEXT("interfaz.json"));
			FString Json;
			TSharedPtr<FJsonObject> Root;
			if (!FFileHelper::LoadFileToString(Json, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) ||
				!Root.IsValid())
			{
				UE_LOG(LogTemp, Warning, TEXT("Lethes: no se lee %s: los botones saldran con su clave"), *Path);
				return Table;
			}
			const TSharedPtr<FJsonObject>* Words = nullptr;
			if (Root->TryGetObjectField(TEXT("rotulos"), Words) && Words != nullptr && Words->IsValid())
			{
				for (const auto& Entry : (*Words)->Values)
				{
					FString Value;
					if (Entry.Value.IsValid() && Entry.Value->TryGetString(Value))
					{
						Table.Words.Add(FString(*Entry.Key), Value);
					}
				}
			}
			const TArray<TSharedPtr<FJsonValue>>* Sectors = nullptr;
			if (Root->TryGetArrayField(TEXT("rueda"), Sectors) && Sectors != nullptr)
			{
				for (const TSharedPtr<FJsonValue>& Value : *Sectors)
				{
					const TSharedPtr<FJsonObject> Sector = Value.IsValid() ? Value->AsObject() : nullptr;
					if (!Sector.IsValid())
					{
						continue;
					}
					FWheelSector& Out = Table.Wheel.AddDefaulted_GetRef();
					FString Action;
					Sector->TryGetStringField(TEXT("texto"), Out.Text);
					Sector->TryGetStringField(TEXT("tecla"), Out.Key);
					Sector->TryGetStringField(TEXT("icono"), Out.Icon);
					Sector->TryGetStringField(TEXT("accion"), Action);
					Out.Action = FName(*Action);
				}
			}
			const TArray<TSharedPtr<FJsonValue>>* Buttons = nullptr;
			if (Root->TryGetArrayField(TEXT("botones"), Buttons) && Buttons != nullptr)
			{
				for (const TSharedPtr<FJsonValue>& Value : *Buttons)
				{
					const TSharedPtr<FJsonObject> Button = Value.IsValid() ? Value->AsObject() : nullptr;
					if (!Button.IsValid())
					{
						continue;
					}
					FBottomButton& Out = Table.Buttons.AddDefaulted_GetRef();
					FString Id;
					Button->TryGetStringField(TEXT("id"), Id);
					Out.Id = FName(*Id);
					Button->TryGetStringField(TEXT("rotulo"), Out.Text);
					Button->TryGetStringField(TEXT("tecla"), Out.Key);
					Button->TryGetStringField(TEXT("icono"), Out.Icon);
					Button->TryGetBoolField(TEXT("demo"), Out.bOn);
					Button->TryGetStringField(TEXT("porque"), Out.Why);
				}
			}
			UE_LOG(LogTemp, Log, TEXT("Lethes: interfaz.json leido: %d rotulos, %d sectores de la rueda, %d botones"), Table.Words.Num(),
				Table.Wheel.Num(), Table.Buttons.Num());
			return Table;
		}
	}

	const FPiece* FindPiece(const TCHAR* Name)
	{
		for (const FPiece& Piece : Pieces)
		{
			if (FCString::Strcmp(Piece.Name, Name) == 0)
			{
				return &Piece;
			}
		}
		return nullptr;
	}

	FSlateBrush Brush(const TCHAR* Name, const FLinearColor& Tint)
	{
		const FPiece* Piece = FindPiece(Name);
		return Piece != nullptr ? BrushSized(Name, static_cast<float>(Piece->Width), static_cast<float>(Piece->Height), Tint)
		                        : BrushSized(Name, 16.0f, 16.0f, Tint);
	}

	FSlateBrush BrushSized(const TCHAR* Name, float Width, float Height, const FLinearColor& Tint)
	{
		FSlateBrush Out;
		Out.ImageSize = FVector2D(Width, Height); // PC: comprobar firma (UE 5.2+: FDeprecateSlateVector2D from FVector2D)
		const FPiece* Piece = FindPiece(Name);
		UTexture2D* Texture = Piece != nullptr ? LoadTexture(Name) : nullptr;
		if (Piece == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("Lethes: la pieza %s no esta en la tabla del kit (LethesUi.cpp)"), Name);
		}
		if (Texture == nullptr)
		{
			// A flat panel of the tint (Slate draws a brush with no resource as a plain quad): icons go faint.
			const bool bPanel = Piece != nullptr && (Piece->Draw == EDraw::Box || Piece->Draw == EDraw::Border);
			Out.TintColor = FSlateColor(bPanel ? Color(TEXT("tinta_oscura")) * FLinearColor(1.0f, 1.0f, 1.0f, 0.78f)
			                                   : Tint * FLinearColor(1.0f, 1.0f, 1.0f, 0.25f));
			Out.DrawAs = ESlateBrushDrawType::Image;
			return Out;
		}
		Out.SetResourceObject(Texture);
		Out.TintColor = FSlateColor(Tint);
		const float W = static_cast<float>(FMath::Max(Piece->Width, 1));
		const float H = static_cast<float>(FMath::Max(Piece->Height, 1));
		const FMargin Margin(Piece->Left / W, Piece->Top / H, Piece->Right / W, Piece->Bottom / H);
		switch (Piece->Draw)
		{
			case EDraw::Box:
				Out.DrawAs = ESlateBrushDrawType::Box;
				Out.Margin = Margin;
				break;
			case EDraw::Border:
				Out.DrawAs = ESlateBrushDrawType::Border;
				Out.Margin = Margin;
				break;
			case EDraw::TileBoth:
				Out.DrawAs = ESlateBrushDrawType::Image;
				Out.Tiling = ESlateBrushTileType::Both;
				break;
			case EDraw::TileX:
				Out.DrawAs = ESlateBrushDrawType::Image;
				Out.Tiling = ESlateBrushTileType::Horizontal;
				break;
			default:
				Out.DrawAs = ESlateBrushDrawType::Image;
				break;
		}
		return Out;
	}

	FLinearColor Color(const TCHAR* Name)
	{
		for (const FPaletteColor& Entry : Palette)
		{
			if (FCString::Strcmp(Entry.Name, Name) == 0)
			{
				// The manifest's colours are sRGB, as Xoan picked them on screen.
				return FLinearColor(FColor(static_cast<uint8>((Entry.Rgb >> 16) & 0xFF), static_cast<uint8>((Entry.Rgb >> 8) & 0xFF),
					static_cast<uint8>(Entry.Rgb & 0xFF), 255));
			}
		}
		return FLinearColor(1.0f, 0.0f, 1.0f, 1.0f);
	}

	FSlateFontInfo Font(EFont Face, float DesignPx, int32 LetterSpacing)
	{
		// One runtime font per face of /Game/Interfaz/Fuentes (the importer makes font faces, not fonts):
		// made once and kept.
		static UObject* Fonts[UE_ARRAY_COUNT(FontFaces)] = {};
		static bool bTried = false;
		if (!bTried)
		{
			bTried = true;
			int32 Found = 0;
			for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(FontFaces)); ++Index)
			{
				const FString Path = FString::Printf(TEXT("/Game/Interfaz/Fuentes/%s.%s"), FontFaces[Index], FontFaces[Index]);
				if (UFont* Ready = LoadObject<UFont>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet))
				{
					Fonts[Index] = Ready; // the import made a font of its own
					++Found;
					continue;
				}
				UFontFace* FaceAsset = LoadObject<UFontFace>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
				if (FaceAsset == nullptr)
				{
					continue;
				}
				// PC: comprobar firma (5.9: GetMutableInternalCompositeFont; FontCacheType public; FFontData(const UObject*, int32)).
				UFont* Runtime = NewObject<UFont>(GetTransientPackage(), NAME_None, RF_Transient);
				Runtime->FontCacheType = EFontCacheType::Runtime;
				FTypefaceEntry& Entry = Runtime->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.AddDefaulted_GetRef();
				Entry.Name = FName(TEXT("Regular"));
				Entry.Font = FFontData(FaceAsset);
				Runtime->AddToRoot();
				Fonts[Index] = Runtime;
				++Found;
			}
			UE_LOG(LogTemp, Log, TEXT("Lethes: fuentes de la interfaz: %d de %d (/Game/Interfaz/Fuentes)"), Found,
				static_cast<int32>(UE_ARRAY_COUNT(FontFaces)));
		}
		const float Points = DesignPx * 0.75f;
		if (Face == EFont::Mono)
		{
			FSlateFontInfo Mono = FCoreStyle::GetDefaultFontStyle(FName(TEXT("Mono")), Points);
			Mono.LetterSpacing = LetterSpacing;
			return Mono;
		}
		const int32 Index = static_cast<int32>(Face);
		FSlateFontInfo Info;
		if (Fonts[Index] != nullptr)
		{
			Info = FSlateFontInfo(Fonts[Index], Points);
		}
		else
		{
			const TCHAR* Typeface = Face == EFont::Italic ? TEXT("Italic") : (Face == EFont::Title || Face == EFont::BodyMedium) ? TEXT("Bold") : TEXT("Regular");
			Info = FCoreStyle::GetDefaultFontStyle(FName(Typeface), Points);
		}
		Info.LetterSpacing = LetterSpacing;
		return Info;
	}

	FString LabelString(const TCHAR* Key)
	{
		FLabels& Table = Labels();
		if (const FString* Found = Table.Words.Find(FString(Key)))
		{
			return *Found;
		}
		if (!Table.Told.Contains(FString(Key)))
		{
			Table.Told.Add(FString(Key));
			UE_LOG(LogTemp, Warning, TEXT("Lethes: falta el rotulo \"%s\" en game/Datos/interfaz.json"), Key);
		}
		return FString(Key);
	}

	FText Label(const TCHAR* Key)
	{
		return FText::FromString(LabelString(Key));
	}

	const TArray<FWheelSector>& Wheel()
	{
		return Labels().Wheel;
	}

	const TArray<FBottomButton>& BottomButtons()
	{
		return Labels().Buttons;
	}

	FString After(const FString& Line, const TCHAR* Prefix)
	{
		const FString Trimmed = Line.TrimStart();
		return Trimmed.StartsWith(Prefix, ESearchCase::CaseSensitive) ? Trimmed.Mid(FCString::Strlen(Prefix)).TrimStartAndEnd() : FString();
	}

	TArray<FString> Parts(const FString& Line)
	{
		TArray<FString> Out;
		const FString Separator = FString(TEXT(" ")) + Ch(0x00B7) + TEXT(" ");
		Line.TrimStartAndEnd().ParseIntoArray(Out, *Separator, true);
		return Out;
	}

	FString Unframe(const FString& Line)
	{
		FString Out = Line.TrimStartAndEnd();
		// "== 4 de abril de 300 a. C. . primavera . ... ==" (the report) and "--- Manana . ... ---" (Una vida, em dashes).
		const FString Dash = Ch(0x2014);
		for (const FString& Frame : {FString(TEXT("==")), Dash})
		{
			if (Out.StartsWith(Frame) && Out.EndsWith(Frame) && Out.Len() > 2 * Frame.Len())
			{
				Out = Out.Mid(Frame.Len(), Out.Len() - 2 * Frame.Len()).TrimStartAndEnd();
			}
		}
		return Out;
	}

	TArray<FString> Runs(const FString& Line, int32 MinSpaces)
	{
		TArray<FString> Out;
		FString Piece;
		int32 Spaces = 0;
		for (int32 Index = 0; Index < Line.Len(); ++Index)
		{
			const TCHAR C = Line[Index];
			if (C == TEXT(' '))
			{
				++Spaces;
				continue;
			}
			if (Spaces >= MinSpaces && !Piece.IsEmpty())
			{
				Out.Add(Piece);
				Piece.Reset();
			}
			else if (Spaces > 0 && !Piece.IsEmpty())
			{
				Piece += FString::ChrN(Spaces, TEXT(' '));
			}
			Spaces = 0;
			Piece.AppendChar(C);
		}
		if (!Piece.IsEmpty())
		{
			Out.Add(Piece);
		}
		return Out;
	}

	bool IsTyped(const FString& Line)
	{
		const FString Trimmed = Line.TrimStart();
		const FString Quote = Ch(0x00AB);
		return Trimmed.StartsWith(FString(TEXT("Escribe ")) + Quote) || Trimmed.StartsWith(FString(TEXT("(o ")) + Quote) || Trimmed.StartsWith(TEXT("> ")) ||
			Trimmed.Contains(Quote + TEXT("seguir") + Ch(0x00BB)); // «No hay nada que decidir ahora: «seguir» o «dia» siguen.»
	}

	bool TheftChoices(const FString& Line, FString& OutQuestion, TArray<FTheftChoice>& OutChoices, FString& OutNote)
	{
		OutChoices.Reset();
		OutNote.Reset();
		FString Rest = Line.TrimStartAndEnd();
		const bool bChase = Rest.StartsWith(TEXT("perseguir "));
		if ((!bChase && !Rest.StartsWith(TEXT("encuentro "))) || !Rest.Contains(TEXT(" | ")))
		{
			return false;
		}
		const FString Verb = bChase ? TEXT("perseguir ") : TEXT("encuentro ");
		// The note in brackets: of «juntar» in the first line, at the end in the others.
		int32 Open = INDEX_NONE;
		int32 Close = INDEX_NONE;
		if (Rest.FindChar(TEXT('('), Open) && Rest.FindLastChar(TEXT(')'), Close) && Close > Open)
		{
			OutNote = Rest.Mid(Open + 1, Close - Open - 1);
			Rest = Rest.Left(Open) + Rest.Mid(Close + 1);
		}
		TArray<FString> Listed;
		Rest.ParseIntoArray(Listed, TEXT("|"));
		FString Number; // of the theft, when there are two
		for (int32 Index = 0; Index < Listed.Num(); ++Index)
		{
			FString Word = Listed[Index].TrimStartAndEnd();
			Word.RemoveFromStart(Verb);
			TArray<FString> Words;
			Word.ParseIntoArrayWS(Words);
			if (Words.Num() > 1 && Words[0].IsNumeric())
			{
				Number = Words[0] + TEXT(" ");
				Words.RemoveAt(0);
			}
			if (Words.Num() == 0)
			{
				continue;
			}
			if (Index == 0)
			{
				OutQuestion = LabelString(bChase ? TEXT("robo_salir") : Words[0] == TEXT("dejarlos-ir") ? TEXT("robo_si_sueltan") : TEXT("robo_si_alcanzais"));
			}
			if (Words[0] != TEXT("juntar"))
			{
				OutChoices.Add({LabelString(*(FString(bChase ? TEXT("perseguir_") : TEXT("encuentro_")) + Words[0])), Verb + Number + Words[0]});
				continue;
			}
			// «de tres a ocho», in words as the text says it; without them, gathering does not bring anybody more.
			static const TCHAR* const Counts[] = {TEXT("dos"), TEXT("tres"), TEXT("cuatro"), TEXT("cinco"), TEXT("seis"), TEXT("siete"), TEXT("ocho"), TEXT("nueve"), TEXT("diez")};
			TArray<FString> Said;
			OutNote.Replace(TEXT(";"), TEXT(" ")).Replace(TEXT(","), TEXT(" ")).ParseIntoArrayWS(Said);
			int32 From = 0;
			int32 To = 0;
			for (int32 Word_ = 0; Word_ + 3 < Said.Num() && To == 0; ++Word_)
			{
				for (int32 Low = 0; Low < UE_ARRAY_COUNT(Counts); ++Low)
				{
					for (int32 High = Low; High < UE_ARRAY_COUNT(Counts); ++High)
					{
						if (Said[Word_] == TEXT("de") && Said[Word_ + 1] == Counts[Low] && Said[Word_ + 2] == TEXT("a") && Said[Word_ + 3] == Counts[High])
						{
							From = Low + 2;
							To = High + 2;
						}
					}
				}
			}
			for (int32 People = From; People > 0 && People <= To; ++People)
			{
				OutChoices.Add({People == From ? LabelString(TEXT("perseguir_juntar")) + FString::Printf(TEXT(" %d"), People) : FString::FromInt(People),
					Verb + Number + FString::Printf(TEXT("juntar %d"), People)});
			}
		}
		return OutChoices.Num() > 0;
	}

	void SayTheft(TArray<FString>& Said, const FString& Command)
	{
		// One answer to each question: whether to go; what to do if they are caught; what if they drop the cattle.
		const auto Question = [](const FString& One)
		{
			return One.StartsWith(TEXT("perseguir ")) ? 0 : One.EndsWith(TEXT("dejarlos-ir")) || One.EndsWith(TEXT("ir-tras-ellos")) ? 2 : 1;
		};
		Said.RemoveAll([&Question, &Command](const FString& One) { return Question(One) == Question(Command); });
		Said.Add(Command);
	}

	void AddTheftChoices(UWidgetTree& Tree, UVerticalBox& Box, const FString& Line, const TArray<FString>& Said, TFunction<void(const FString&)> Send)
	{
		FString Question;
		FString Note;
		TArray<FTheftChoice> Choices;
		if (!TheftChoices(Line, Question, Choices, Note))
		{
			return;
		}
		AddV(Box, Text(Tree, Question, EFont::Title, 13.0f, TEXT("ocre"), true, 60), 3.0f);
		UWrapBox* Row = Tree.ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
		for (const FTheftChoice& Choice : Choices)
		{
			const FString Command = Choice.Command;
			ULethesButton* Button = ULethesButton::Make(Tree, Said.Contains(Command) ? TEXT("boton_cinta_principal") : TEXT("boton_cinta"), [Send, Command]() { Send(Command); });
			Button->SetLabel(Tree, Choice.Label, nullptr, 14.0f);
			if (UWrapBoxSlot* PieceSlot = Row->AddChildToWrapBox(Button))
			{
				PieceSlot->SetPadding(FMargin(0.0f, 0.0f, 5.0f, 4.0f));
			}
		}
		AddV(Box, Row, 1.0f);
		if (!Note.IsEmpty())
		{
			AddV(Box, Text(Tree, Note, EFont::Italic, 12.0f, TEXT("texto_suave")), 6.0f);
		}
	}

	void AddThefts(UWidgetTree& Tree, UVerticalBox& Box, const TArray<FString>& Lines, const FTheftDesk& Desk)
	{
		const FString Dot = FString(TEXT(" ")) + FString::Chr(static_cast<TCHAR>(0x00B7)) + TEXT(" ");
		const auto Row = [&Tree, &Box]()
		{
			UWrapBox* Made = Tree.ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
			AddV(Box, Made, 5.0f)->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 5.0f));
			return Made;
		};
		const auto Button = [&Tree](UWrapBox& In, const FString& Words, bool bChosen, TFunction<void()> Do)
		{
			ULethesButton* Made = ULethesButton::Make(Tree, bChosen ? TEXT("boton_cinta_principal") : TEXT("boton_cinta"), MoveTemp(Do));
			Made->SetLabel(Tree, Words, nullptr, 13.0f);
			if (UWrapBoxSlot* PieceSlot = In.AddChildToWrapBox(Made))
			{
				PieceSlot->SetPadding(FMargin(0.0f, 0.0f, 5.0f, 4.0f));
			}
		};
		// «  vecinos: 1 los de Alto do Castro (os habláis) · 2 los de abajo (...)»: whom the orders name, by number.
		TArray<TPair<FString, FString>> Neighbours;
		for (const FString& Line : Lines)
		{
			FString List = Line.TrimStart();
			if (!List.RemoveFromStart(TEXT("vecinos: ")))
			{
				continue;
			}
			int32 Hint = List.Find(FString(TEXT(" (")) + FString::Chr(static_cast<TCHAR>(0x00AB)));
			TArray<FString> Each;
			(Hint > 0 ? List.Left(Hint) : List).ParseIntoArray(Each, *Dot);
			for (const FString& One : Each)
			{
				FString Number;
				FString Name;
				if (One.Split(TEXT(" "), &Number, &Name) && Number.IsNumeric())
				{
					Neighbours.Emplace(Number, Name);
				}
			}
		}
		// The buttons of a theft: what to do; then with whom; and for asking around, who goes.
		const auto Actions = [&](const FString& Theft)
		{
			UWrapBox* Verbs = Row();
			for (const TCHAR* Key : {TEXT("robo_acusar"), TEXT("robo_ver-ganado"), TEXT("robo_preguntar")})
			{
				const FName Name(Key + 5); // the order: without "robo_"
				const bool bOn = Desk.Pick.Theft == Theft && Desk.Pick.Verb == Name;
				const bool bGoes = Desk.bSheGoes && Name == FName(TEXT("preguntar"));
				Button(*Verbs, LabelString(bGoes ? TEXT("robo_preguntar_tu") : Key), bOn, [Choose = Desk.Choose, Theft, Name, bOn]()
				{
					Choose(bOn ? FTheftPick() : FTheftPick{Theft, Name, FString()});
				});
			}
			Button(*Verbs, LabelString(TEXT("robo_dejarlo")), false, [Send = Desk.Send, Theft]() { Send(TEXT("dejarlo ") + Theft); });
			if (Desk.Pick.Theft != Theft || Desk.Pick.Verb.IsNone())
			{
				return;
			}
			const bool bAsk = Desk.Pick.Verb == FName(TEXT("preguntar")) && !Desk.bSheGoes; // then, who goes
			const FString Verb = Desk.Pick.Verb.ToString();
			AddV(Box, Text(Tree, LabelString(TEXT("robo_a_quien")), EFont::Title, 13.0f, TEXT("ocre"), true, 60), 3.0f);
			UWrapBox* Whom = Row();
			for (const TPair<FString, FString>& One : Neighbours)
			{
				const FString Number = One.Key;
				Button(*Whom, One.Value, Desk.Pick.Neighbour == Number, [Choose = Desk.Choose, Send = Desk.Send, Theft, Verb, Number, bAsk]()
				{
					if (bAsk)
					{
						Choose({Theft, FName(*Verb), Number});
						return;
					}
					const FString Command = Verb + TEXT(" ") + Theft + TEXT(" ") + Number;
					Choose(FTheftPick());
					Send(Command);
				});
			}
			if (!bAsk || Desk.Pick.Neighbour.IsEmpty())
			{
				return;
			}
			AddV(Box, Text(Tree, LabelString(TEXT("robo_quien_va")), EFont::Title, 13.0f, TEXT("ocre"), true, 60), 3.0f);
			UWrapBox* Who = Row();
			for (const TPair<int32, FString>& Person : Desk.Goers)
			{
				const int32 Id = Person.Key;
				Button(*Who, Person.Value, false, [Choose = Desk.Choose, Send = Desk.Send, Theft, Id, Neighbour = Desk.Pick.Neighbour]()
				{
					const FString Command = FString::Printf(TEXT("preguntar %d "), Id) + Theft + TEXT(" ") + Neighbour;
					Choose(FTheftPick());
					Send(Command);
				});
			}
		};
		bool bUnknown = false;  // under "ROBOS SIN AVERIGUAR"
		FString Case;           // the theft whose lines are being written, to put its buttons after them
		TArray<FString> Plain;
		const auto Flush = [&]()
		{
			Desk.AddLines(Plain);
			Plain.Reset();
			if (!Case.IsEmpty() && bUnknown && (!Desk.bSheGoes || Desk.Hers.Contains(FCString::Atoi(*Case))))
			{
				Actions(Case);
			}
			Case.Reset();
		};
		for (const FString& Line : Lines)
		{
			const FString Trimmed = Line.TrimStart();
			const int32 Indent = Line.Len() - Trimmed.Len();
			FString Number;
			FString Rest;
			const bool bCase = Indent == 2 && Trimmed.Split(Dot, &Number, &Rest) && Number.IsNumeric();
			if (Indent <= 2 && (bCase || !Case.IsEmpty()))
			{
				Flush();
			}
			if (Indent == 0)
			{
				bUnknown = Trimmed.StartsWith(TEXT("ROBOS SIN AVERIGUAR"), ESearchCase::CaseSensitive);
			}
			if (Trimmed.Contains(TEXT("<robo>")) || Trimmed.StartsWith(TEXT("vecinos: ")))
			{
				continue; // what to type: the buttons above
			}
			if (bCase)
			{
				Case = Number;
			}
			Plain.Add(Line);
			const FString GoFor = TEXT("ir-a-por ") + Case;
			if (!Case.IsEmpty() && !bUnknown && !Desk.bSheGoes && Trimmed.Contains(GoFor))
			{
				Desk.AddLines(Plain);
				Plain.Reset();
				Button(*Row(), LabelString(TEXT("robo_ir_a_por")), false, [Send = Desk.Send, GoFor]() { Send(GoFor); });
			}
		}
		Flush();
	}

	bool IsTabular(const FString& Line)
	{
		return Runs(Line.TrimStart(), 3).Num() >= 3;
	}

	int32 LightOf(const FString& Cell, FString& OutRest)
	{
		const FString Trimmed = Cell.TrimStartAndEnd();
		// state_word of larder_text.cpp (despensa v2, P1361): the five states, and with
		// a range "?..?" around; until the kit has five shapes (D7, Xoan), on the three
		// lights of E1: escasez and justo por ahora red, suficiente amber, the others green.
		const FString Ano = FString(TEXT("A")) + Ch(0x00D1) + TEXT("O");
		const FString Open = FString(TEXT("")) + Ch(0x00BF);
		const FString Plain[5] = {FString(TEXT("ESCASEZ")), FString(TEXT("JUSTO POR AHORA")), FString(TEXT("SUFICIENTE")),
			FString(TEXT("PARA UN ")) + Ano + TEXT(" MALO"), FString(TEXT("SOBRA"))};
		const int32 PlainLight[5] = {0, 0, 1, 2, 2};
		struct FWord
		{
			FString Word;
			int32 Light;
		};
		TArray<FWord> Words;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Words.Add({Open + Plain[Index] + TEXT("?"), PlainLight[Index]});
			Words.Add({Plain[Index], PlainLight[Index]});
		}
		for (const auto& Entry : Words)
		{
			if (Trimmed.EndsWith(Entry.Word, ESearchCase::CaseSensitive) &&
				(Trimmed.Len() == Entry.Word.Len() || Trimmed[Trimmed.Len() - Entry.Word.Len() - 1] == TEXT(' ')))
			{
				OutRest = Trimmed.Left(Trimmed.Len() - Entry.Word.Len()).TrimEnd();
				return Entry.Light;
			}
		}
		OutRest = Trimmed;
		return -1;
	}

	const TCHAR* LightPiece(int32 Light, bool bLarge)
	{
		static const TCHAR* const Small[4] = {TEXT("semaforo_rojo_16"), TEXT("semaforo_ambar_16"), TEXT("semaforo_verde_16"), TEXT("semaforo_nocuenta_16")};
		static const TCHAR* const Large[4] = {TEXT("semaforo_rojo_28"), TEXT("semaforo_ambar_28"), TEXT("semaforo_verde_28"), TEXT("semaforo_nocuenta_28")};
		const int32 Index = FMath::Clamp(Light, 0, 3);
		return bLarge ? Large[Index] : Small[Index];
	}

	UTextBlock* Text(UWidgetTree& Tree, const FString& Value, EFont Face, float DesignPx, const TCHAR* ColorName, bool bWrap,
		int32 LetterSpacing)
	{
		UTextBlock* Block = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(FText::FromString(Value));
		Block->SetFont(Font(Face, DesignPx, LetterSpacing));
		Block->SetColorAndOpacity(FSlateColor(Color(ColorName)));
		Block->SetAutoWrapText(bWrap);
		Block->SetVisibility(ESlateVisibility::HitTestInvisible);
		return Block;
	}
}

namespace LethesUi
{
	UImage* Icon(UWidgetTree& Tree, const TCHAR* Piece, float Size, const TCHAR* Tint)
	{
		UImage* Image = Tree.ConstructWidget<UImage>(UImage::StaticClass());
		Image->SetBrush(BrushSized(Piece, Size, Size, Color(Tint)));
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
		return Image;
	}

	UCanvasPanelSlot* Place(UCanvasPanel& Canvas, UWidget* Widget, const FVector2D& Anchor, const FVector2D& Alignment,
		const FVector2D& Position)
	{
		UCanvasPanelSlot* Slot = Canvas.AddChildToCanvas(Widget);
		Slot->SetAnchors(FAnchors(static_cast<float>(Anchor.X), static_cast<float>(Anchor.Y)));
		Slot->SetAlignment(Alignment);
		Slot->SetPosition(Position);
		Slot->SetAutoSize(true);
		return Slot;
	}

	UHorizontalBoxSlot* AddH(UHorizontalBox& Box, UWidget* Widget, float Right, bool bFill)
	{
		UHorizontalBoxSlot* Slot = Box.AddChildToHorizontalBox(Widget);
		Slot->SetVerticalAlignment(VAlign_Center);
		Slot->SetPadding(FMargin(0.0f, 0.0f, Right, 0.0f));
		if (bFill)
		{
			Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		return Slot;
	}

	UVerticalBoxSlot* AddV(UVerticalBox& Box, UWidget* Widget, float Bottom)
	{
		UVerticalBoxSlot* Slot = Box.AddChildToVerticalBox(Widget);
		Slot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, Bottom));
		Slot->SetHorizontalAlignment(HAlign_Fill);
		return Slot;
	}

	static bool AddColumns(UWidgetTree& Tree, UVerticalBox& Box, const TArray<FString>& Lines, int32 From, int32 End, const TCHAR* Ink)
	{
		// A table of the text (lines whose columns are aligned with spaces) in columns of the width of the panel, each
		// cell going on below when it does not fit: monospaced, the wide ones were cut on the right. A column starts
		// after two or more places that are blank in every line. False if the lines do not share three columns.
		int32 Length = 0;
		for (int32 Index = From; Index < End; ++Index)
		{
			Length = FMath::Max(Length, Lines[Index].Len());
		}
		TArray<int32> Starts;
		int32 Blank = 2; // the indent, whatever it is, is no column
		for (int32 At = 0; At < Length; ++At)
		{
			bool bBlank = true;
			for (int32 Index = From; Index < End && bBlank; ++Index)
			{
				bBlank = At >= Lines[Index].Len() || Lines[Index][At] == TEXT(' ');
			}
			if (bBlank)
			{
				++Blank;
				continue;
			}
			if (Blank >= 2)
			{
				Starts.Add(At);
			}
			Blank = 0;
		}
		if (End - From < 2 || Starts.Num() < 3)
		{
			return false;
		}
		const auto CellOf = [&Lines, &Starts](int32 Index, int32 Column)
		{
			const int32 Stop = Column + 1 < Starts.Num() ? Starts[Column + 1] : Lines[Index].Len();
			return Lines[Index].Mid(Starts[Column], FMath::Max(0, Stop - Starts[Column])).TrimStartAndEnd();
		};
		TArray<float> Weights;
		for (int32 Column = 0; Column < Starts.Num(); ++Column)
		{
			int32 Widest = 3;
			int32 Word = 3; // the longest word: a cell can break between words, never inside one
			for (int32 Index = From; Index < End; ++Index)
			{
				const FString Cell = CellOf(Index, Column);
				Widest = FMath::Max(Widest, Cell.Len());
				TArray<FString> Words;
				Cell.ParseIntoArray(Words, TEXT(" "), true);
				for (const FString& One : Words)
				{
					Word = FMath::Max(Word, One.Len());
				}
			}
			Weights.Add(static_cast<float>(FMath::Max(Word, FMath::Min(Widest, 16)) + 2));
		}
		for (int32 Index = From; Index < End; ++Index)
		{
			UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			for (int32 Column = 0; Column < Starts.Num(); ++Column)
			{
				UHorizontalBoxSlot* CellSlot = AddH(*Row, Text(Tree, CellOf(Index, Column), EFont::Body, 14.0f, Ink), 8.0f, true);
				FSlateChildSize Share(ESlateSizeRule::Fill);
				Share.Value = Weights[Column];
				CellSlot->SetSize(Share);
				CellSlot->SetVerticalAlignment(VAlign_Top);
			}
			AddV(Box, Row, 3.0f);
		}
		return true;
	}

	void AddLines(UWidgetTree& Tree, UVerticalBox& Box, const TArray<FString>& Lines, int32 From, bool bOnPaper, TFunction<bool(const FString&)> Own)
	{
		// The text as it is: its indent kept, its tables (columns aligned with spaces) in a monospaced face, its
		// headings (a line that ends in ':' or is in capitals) in the titles' face.
		const TCHAR* Ink = bOnPaper ? TEXT("tinta") : TEXT("texto");
		for (int32 Index = From; Index < Lines.Num(); ++Index)
		{
			const FString& Line = Lines[Index];
			const FString Trimmed = Line.TrimStart();
			if (Trimmed.IsEmpty())
			{
				AddV(Box, Tree.ConstructWidget<USpacer>(USpacer::StaticClass()), 6.0f);
				continue;
			}
			if (IsTabular(Line))
			{
				int32 End = Index + 1;
				while (End < Lines.Num() && Runs(Lines[End].TrimStart(), 2).Num() >= 3) // a long first cell leaves two spaces
				{
					++End;
				}
				if (AddColumns(Tree, Box, Lines, Index, End, Ink))
				{
					Index = End - 1;
					continue;
				}
			}
			if (Own && Own(Line))
			{
				continue;
			}
			const int32 Indent = Line.Len() - Trimmed.Len();
			UTextBlock* Written = nullptr;
			if (IsTabular(Line))
			{
				Written = Text(Tree, Line, EFont::Mono, 12.0f, Ink, false);
			}
			else if (Indent == 0 && (Trimmed.EndsWith(TEXT(":")) || (Trimmed.Len() > 3 &&
				Trimmed.Left(4).Equals(Trimmed.Left(4).ToUpper(), ESearchCase::CaseSensitive) &&
				!Trimmed.Left(4).Equals(Trimmed.Left(4).ToLower(), ESearchCase::CaseSensitive))))
			{
				Written = Text(Tree, Trimmed, EFont::Title, 14.0f, bOnPaper ? TEXT("tinta_titulo") : TEXT("ocre"), true, 80);
			}
			else
			{
				Written = Text(Tree, Trimmed, EFont::Body, 14.0f, Ink);
			}
			UVerticalBoxSlot* LineSlot = AddV(Box, Written, 3.0f);
			LineSlot->SetPadding(FMargin(IsTabular(Line) ? 0.0f : 6.0f * static_cast<float>(Indent), 0.0f, 0.0f, 3.0f));
		}
	}

	// The provisional portraits (Xoan; game/Fuentes/Retratos/manifiesto.json "eleccion"): by sex and band of age, always
	// the same one for a person until she grows out of the band.
	FString PortraitName(int32 Person, bool bMale, int32 AgeYears)
	{
		struct FBand
		{
			FString Name;
			int32 From = 0;
			int32 To = 0;
		};
		static TArray<FBand> Bands;
		static TMap<FString, TArray<FString>> Faces; // "F/adulto"
		static bool bRead = false;
		if (!bRead)
		{
			bRead = true;
			FString Json;
			TSharedPtr<FJsonObject> Root;
			const FString Path = FPaths::Combine(FPaths::ProjectDir(), TEXT("Fuentes"), TEXT("Retratos"), TEXT("manifiesto.json"));
			if (FFileHelper::LoadFileToString(Json, *Path) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) && Root.IsValid())
			{
				for (const TSharedPtr<FJsonValue>& Value : Root->GetArrayField(TEXT("bandas")))
				{
					const TSharedPtr<FJsonObject> One = Value->AsObject();
					Bands.Add({One->GetStringField(TEXT("banda")), One->GetIntegerField(TEXT("edad_min")), One->GetIntegerField(TEXT("edad_max"))});
				}
				for (const TSharedPtr<FJsonValue>& Value : Root->GetArrayField(TEXT("retratos")))
				{
					const TSharedPtr<FJsonObject> One = Value->AsObject();
					Faces.FindOrAdd(One->GetStringField(TEXT("sexo")) + TEXT("/") + One->GetStringField(TEXT("banda"))).Add(One->GetStringField(TEXT("nombre")));
				}
			}
		}
		for (const FBand& Band : Bands)
		{
			const TArray<FString>* Among = AgeYears >= Band.From && AgeYears <= Band.To ? Faces.Find(FString(bMale ? TEXT("M/") : TEXT("F/")) + Band.Name) : nullptr;
			if (Among != nullptr && Among->Num() > 0)
			{
				return (*Among)[static_cast<int32>((static_cast<uint32>(Person) * 2654435761u) % static_cast<uint32>(Among->Num()))];
			}
		}
		return FString();
	}

	UWidget* Portrait(UWidgetTree& Tree, int32 Person, bool bMale, int32 AgeYears, float Size)
	{
		const FString Name = PortraitName(Person, bMale, AgeYears);
		UTexture2D* Face = Name.IsEmpty() ? nullptr : LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Interfaz/Retratos/T_%s.T_%s"), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		UOverlay* Ring = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Ring->SetVisibility(ESlateVisibility::HitTestInvisible);
		UWidget* Inside = nullptr;
		if (Face != nullptr)
		{
			UImage* Image = Tree.ConstructWidget<UImage>(UImage::StaticClass());
			FSlateBrush Round;
			Round.SetResourceObject(Face);
			Round.ImageSize = FVector2D(Size * 0.82, Size * 0.82);
			Round.DrawAs = ESlateBrushDrawType::RoundedBox;
			Round.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
			Image->SetBrush(Round);
			Inside = Image;
		}
		else
		{
			Inside = Icon(Tree, TEXT("ic_gente"), Size * 0.46f, TEXT("texto_suave"));
		}
		UOverlaySlot* InsideSlot = Ring->AddChildToOverlay(Inside);
		InsideSlot->SetHorizontalAlignment(HAlign_Center);
		InsideSlot->SetVerticalAlignment(VAlign_Center);
		UImage* Rim = Tree.ConstructWidget<UImage>(UImage::StaticClass());
		Rim->SetBrush(BrushSized(TEXT("ficha_retrato_aro"), Size, Size));
		Ring->AddChildToOverlay(Rim);
		return Ring;
	}

	UWidget* GlassPanel(UWidgetTree& Tree, UCanvasPanel& Canvas, bool bRight, float Width, float MaxHeight, float Top,
		UVerticalBox*& OutBody, UVerticalBox*& OutFooter)
	{
		USizeBox* Size = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(Width);
		Size->SetMaxDesiredHeight(MaxHeight);
		UOverlay* Layers = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
		Size->SetContent(Layers);
		UBackgroundBlur* Blur = Tree.ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass());
		Blur->SetBlurStrength(10.0f);
		UOverlaySlot* BlurSlot = Layers->AddChildToOverlay(Blur);
		BlurSlot->SetPadding(FMargin(8.0f));
		BlurSlot->SetHorizontalAlignment(HAlign_Fill);
		BlurSlot->SetVerticalAlignment(VAlign_Fill);
		UBorder* Border = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrush(Brush(TEXT("panel_cristal")));
		Border->SetPadding(FMargin(36.0f, 28.0f)); // clear of the rosettes of its corners
		UOverlaySlot* BorderSlot = Layers->AddChildToOverlay(Border);
		BorderSlot->SetHorizontalAlignment(HAlign_Fill);
		BorderSlot->SetVerticalAlignment(VAlign_Fill);
		UScrollBox* Scroll = Tree.ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
		UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Border->SetContent(Column);
		AddV(*Column, Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		OutFooter = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		AddV(*Column, OutFooter);
		OutBody = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Scroll->AddChild(OutBody);
		Place(Canvas, Size, FVector2D(bRight ? 1.0 : 0.0, 0.0), FVector2D(bRight ? 1.0 : 0.0, 0.0), FVector2D(bRight ? -16.0 : 16.0, Top));
		return Size;
	}

	UWidget* DaysRow(UWidgetTree& Tree, int32 Chosen, TFunction<void(int32)> Choose)
{
	UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (const TPair<int32, FString>& Entry : TArray<TPair<int32, FString>>{{1, LabelString(TEXT("dias_1"))}, {3, LabelString(TEXT("dias_3"))}, {7, LabelString(TEXT("dias_7"))}})
	{
		const int32 Days = Entry.Key;
		ULethesButton* Button = ULethesButton::Make(Tree, Days == Chosen ? TEXT("boton_cinta_principal") : TEXT("boton_cinta"), [Choose, Days]() { Choose(Days); });
		Button->SetLabel(Tree, Entry.Value, nullptr, 13.0f);
		AddH(*Row, Button, 6.0f);
	}
	return Row;
}

UEditableTextBox* CommandInput(UWidgetTree& Tree)
{
	UEditableTextBox* Box = Tree.ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	// The dark glass of the panels with the light words of the kit (the engine's box is white with a huge hint).
	FEditableTextBoxStyle BoxStyle = Box->GetWidgetStyle();
	const FSlateBrush Glass = Brush(TEXT("cristal_simple"));
	BoxStyle.SetBackgroundImageNormal(Glass).SetBackgroundImageHovered(Glass).SetBackgroundImageFocused(Glass).SetBackgroundImageReadOnly(Glass);
	BoxStyle.SetFont(Font(EFont::Body, 15.0f));
	BoxStyle.SetForegroundColor(Color(TEXT("texto")));
	BoxStyle.SetFocusedForegroundColor(Color(TEXT("texto")));
	BoxStyle.SetPadding(FMargin(10.0f, 6.0f));
	Box->SetWidgetStyle(BoxStyle);
	Box->SetHintText(Label(TEXT("orden_libre")));
	return Box;
}

UWidget* Band(UWidgetTree& Tree)
	{
		UImage* Image = Tree.ConstructWidget<UImage>(UImage::StaticClass());
		Image->SetBrush(Brush(TEXT("sogueado_crema"), Color(TEXT("texto_apagado"))));
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
		return Image;
	}
}

ULethesButton* ULethesButton::Make(UWidgetTree& Tree, const TCHAR* Family, TFunction<void()> InAction)
{
	ULethesButton* Button = Tree.ConstructWidget<ULethesButton>(ULethesButton::StaticClass());
	Button->Action = MoveTemp(InAction);
	Button->OnClicked.AddDynamic(Button, &ULethesButton::HandleClicked);
	int32 Padding = 12;
	int32 ShiftX = 0;
	int32 ShiftY = 0;
	for (const LethesUi::FButtonFamily& Entry : LethesUi::ButtonFamilies)
	{
		if (FCString::Strcmp(Entry.Name, Family) == 0)
		{
			const auto ToColor = [](uint32 Rgb)
			{
				return FLinearColor(FColor(static_cast<uint8>((Rgb >> 16) & 0xFF), static_cast<uint8>((Rgb >> 8) & 0xFF), static_cast<uint8>(Rgb & 0xFF), 255));
			};
			Button->TextOn = ToColor(Entry.TextOn);
			Button->TextOff = ToColor(Entry.TextOff);
			Padding = Entry.Padding;
			ShiftX = Entry.PressedX;
			ShiftY = Entry.PressedY;
		}
	}
	const FString Base(Family);
	const auto State = [&Base](const TCHAR* Name) { return LethesUi::Brush(*(Base + TEXT("_") + Name)); };
	const FMargin Normal(static_cast<float>(Padding), 6.0f, static_cast<float>(Padding), 6.0f);
	const FMargin Pressed(static_cast<float>(Padding + ShiftX), 6.0f + ShiftY, static_cast<float>(Padding - ShiftX), 6.0f - ShiftY);
	Button->Normal.SetNormal(State(TEXT("normal")));
	Button->Normal.SetHovered(State(TEXT("encima")));
	Button->Normal.SetPressed(State(TEXT("pulsado")));
	Button->Normal.SetDisabled(State(TEXT("apagado")));
	Button->Normal.SetNormalPadding(Normal);
	Button->Normal.SetPressedPadding(Pressed);
	Button->Active = Button->Normal;
	// The active look: "activo" for the speeds, "pulsado" for an open panel or a chosen option.
	const FString ActiveName = Base == TEXT("boton_velocidad") ? TEXT("activo") : TEXT("pulsado");
	Button->Active.SetNormal(State(*ActiveName));
	Button->Active.SetHovered(State(*ActiveName));
	Button->SetStyle(Button->Normal);
	Button->SetCursor(EMouseCursor::Hand);
	return Button;
}

ULethesButton* ULethesButton::MakeWith(UWidgetTree& Tree, const FSlateBrush& InNormal, const FSlateBrush& InHovered,
	const FLinearColor& InText, TFunction<void()> InAction)
{
	ULethesButton* Button = Tree.ConstructWidget<ULethesButton>(ULethesButton::StaticClass());
	Button->Action = MoveTemp(InAction);
	Button->OnClicked.AddDynamic(Button, &ULethesButton::HandleClicked);
	Button->TextOn = InText;
	Button->TextOff = InText * FLinearColor(1.0f, 1.0f, 1.0f, 0.6f);
	Button->Normal.SetNormal(InNormal);
	Button->Normal.SetHovered(InHovered);
	Button->Normal.SetPressed(InHovered);
	Button->Normal.SetDisabled(InNormal);
	Button->Normal.SetNormalPadding(FMargin(0.0f));
	Button->Normal.SetPressedPadding(FMargin(0.0f, 1.0f, 0.0f, -1.0f));
	Button->Active = Button->Normal;
	Button->Active.SetNormal(InHovered);
	Button->SetStyle(Button->Normal);
	Button->SetCursor(EMouseCursor::Hand);
	return Button;
}

void ULethesButton::SetLabel(UWidgetTree& Tree, const FString& Label, const TCHAR* Icon, float TextPx, LethesUi::EFont Face)
{
	UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Row->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (Icon != nullptr)
	{
		IconImage = Tree.ConstructWidget<UImage>(UImage::StaticClass());
		const float Size = Label.IsEmpty() ? 20.0f : 26.0f;
		IconImage->SetBrush(LethesUi::BrushSized(Icon, Size, Size, TextOn));
		UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(IconImage);
		IconSlot->SetVerticalAlignment(VAlign_Center);
		IconSlot->SetPadding(FMargin(0.0f, 0.0f, Label.IsEmpty() ? 0.0f : 10.0f, 0.0f));
	}
	if (!Label.IsEmpty())
	{
		LabelText = LethesUi::Text(Tree, Label, Face, TextPx, TEXT("texto"), false);
		LabelText->SetColorAndOpacity(FSlateColor(GetIsEnabled() ? TextOn : TextOff));
		UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(LabelText);
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
	SetContent(Row);
}

void ULethesButton::SetActive(bool bActive)
{
	if (bActive != bIsActive)
	{
		bIsActive = bActive;
		SetStyle(bActive ? Active : Normal);
	}
}

void ULethesButton::SetOn(bool bOn, const FString& Why)
{
	SetIsEnabled(bOn);
	if (LabelText != nullptr)
	{
		LabelText->SetColorAndOpacity(FSlateColor(bOn ? TextOn : TextOff));
	}
	if (IconImage != nullptr)
	{
		IconImage->SetColorAndOpacity(bOn ? TextOn : TextOff);
	}
	SetToolTipText(FText::FromString(bOn ? FString() : Why));
}

void ULethesButton::HandleClicked()
{
	if (Action)
	{
		Action();
	}
}

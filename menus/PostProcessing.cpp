/*
 * Post-processing options for the Xash3D / Half-Life custom build.
 * Exposes the renderer's screen-space effects without requiring console commands.
 * r_temporal_feedback is gameplay-driven injury/bleeding presentation, while
 * r_postfx_combine selects an internal renderer path; neither is a visual menu option.
 */

#include "Framework.h"
#include "Bitmap.h"
#include "PicButton.h"
#include "CheckBox.h"

#define ART_BANNER "gfx/shell/head_vidoptions"

class CMenuPostProcessing : public CMenuFramework
{
public:
	CMenuPostProcessing() : CMenuFramework( "CMenuPostProcessing" ), m_bGLActive( false ) { }

private:
	void _Init() override;
	void Reload() override;
	void SaveAndPopMenu() override;

	void SetGLControlsActive( bool active );

	bool m_bGLActive;

	CMenuCheckBox hdr;
	CMenuCheckBox eyeAdaptation;
	CMenuCheckBox bloom;
	CMenuCheckBox sunshafts;
	CMenuCheckBox filmGrain;
	CMenuCheckBox screenBlur;
};

void CMenuPostProcessing::SetGLControlsActive( bool active )
{
	hdr.SetGrayed( !active );
	hdr.SetInactive( !active );
	eyeAdaptation.SetGrayed( !active );
	eyeAdaptation.SetInactive( !active );
	bloom.SetGrayed( !active );
	bloom.SetInactive( !active );
	sunshafts.SetGrayed( !active );
	sunshafts.SetInactive( !active );
	filmGrain.SetGrayed( !active );
	filmGrain.SetInactive( !active );
	screenBlur.SetGrayed( !active );
	screenBlur.SetInactive( !active );
}

void CMenuPostProcessing::SaveAndPopMenu()
{
	hdr.WriteCvar();
	eyeAdaptation.WriteCvar();
	bloom.WriteCvar();
	sunshafts.WriteCvar();
	filmGrain.WriteCvar();
	screenBlur.WriteCvar();

	CMenuFramework::SaveAndPopMenu();
}

void CMenuPostProcessing::_Init()
{
	banner.SetPicture( ART_BANNER );

	hdr.szName = L( "HDR rendering" );
	hdr.szStatusText = L( "Enable high-dynamic-range rendering and tone mapping" );
	hdr.SetCoord( 360, 250 );

	eyeAdaptation.szName = L( "Automatic eye adaptation" );
	eyeAdaptation.szStatusText = L( "Adapt exposure gradually when moving between bright and dark areas" );
	eyeAdaptation.SetCoord( 360, 300 );

	bloom.szName = L( "Bloom" );
	bloom.szStatusText = L( "Add a soft glow around bright parts of the image" );
	bloom.SetCoord( 360, 350 );

	sunshafts.szName = L( "Sunshafts" );
	sunshafts.szStatusText = L( "Render depth-masked sunlight scattering" );
	sunshafts.SetCoord( 360, 400 );

	filmGrain.szName = L( "Film grain" );
	filmGrain.szStatusText = L( "Add subtle animated monochrome film grain" );
	filmGrain.SetCoord( 360, 450 );

	screenBlur.szName = L( "Multi-pass accumulation DOF" );
	screenBlur.szStatusText = L( "Depth-tested framebuffer accumulation using directional image passes for a classic RE4-style depth-of-field effect" );
	screenBlur.SetCoord( 360, 500 );

	AddItem( banner );
	AddButton( L( "Apply" ), nullptr, PC_OK, VoidCb( &CMenuPostProcessing::SaveAndPopMenu ) );
	AddButton( L( "Cancel" ), nullptr, PC_CANCEL, VoidCb( &CMenuFramework::Hide ) );

	// Add the controls before LinkCvar so their parent-bound callbacks are valid.
	AddItem( hdr );
	AddItem( eyeAdaptation );
	AddItem( bloom );
	AddItem( sunshafts );
	AddItem( filmGrain );
	AddItem( screenBlur );

	hdr.LinkCvar( "gl_hdr" );
	eyeAdaptation.LinkCvar( "r_hdr_adaptation" );
	bloom.LinkCvar( "r_bloom" );
	sunshafts.LinkCvar( "r_sunshafts" );
	filmGrain.LinkCvar( "r_film_grain" );
	screenBlur.LinkCvar( "r_classic_dof" );
}

void CMenuPostProcessing::Reload()
{
	m_bGLActive = !strnicmp( EngFuncs::GetCvarString( "r_refdll_loaded" ), "gl", 2 );
	SetGLControlsActive( m_bGLActive );
	CMenuFramework::Reload();
}

ADD_MENU3( menu_postprocessing, CMenuPostProcessing, UI_PostProcessing_Menu );

void UI_PostProcessing_Menu( void )
{
	menu_postprocessing->banner.SetPicture( ART_BANNER );
	menu_postprocessing->szName = L( "Post-processing" );
	menu_postprocessing->Show();
}

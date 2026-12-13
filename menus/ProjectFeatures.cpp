/*
 * Project-specific options for the Xash3D / Half-Life custom build.
 * Keep these controls in mainui rather than requiring console commands.
 */

#include "Framework.h"
#include "Bitmap.h"
#include "PicButton.h"
#include "CheckBox.h"
#include "SpinControl.h"
#include "StringArrayModel.h"

void UI_PostProcessing_Menu( void );

#define ART_BANNER "gfx/shell/head_vidoptions"

static const char *s_MSAAModeNames[] =
{
	"Disabled",
	"2x MSAA",
	"4x MSAA",
	"8x MSAA",
	"16x MSAA"
};

static const int s_MSAASamples[] = { 0, 2, 4, 8, 16 };
static CStringArrayModel s_MSAAModeModel( s_MSAAModeNames, V_ARRAYSIZE( s_MSAAModeNames ) );

static const int s_AnisotropyLevels[] = { 1, 2, 4, 8, 16 };
static const char *s_AnisotropyNames[] =
{
	"Off",
	"2x",
	"4x",
	"8x",
	"16x"
};

class CMenuAnisotropyModel : public CMenuBaseArrayModel
{
public:
	// The list is derived from the current renderer limit, so no cached data needs updating.
	void Update() override { }

	int GetRows() const override
	{
		const float maximum = EngFuncs::GetCvarFloat( "gl_max_anisotropy" );
		if( maximum < 2.0f )
			return 1;

		int rows = 1;
		for( int i = 1; i < V_ARRAYSIZE( s_AnisotropyLevels ); i++ )
		{
			if( s_AnisotropyLevels[i] <= maximum + 0.01f )
				rows++;
		}
		return rows;
	}

	const char *GetText( int line ) override
	{
		if( EngFuncs::GetCvarFloat( "gl_max_anisotropy" ) < 2.0f )
			return "Not supported";

		return s_AnisotropyNames[line];
	}
};

static CMenuAnisotropyModel s_AnisotropyModel;


class CMenuProjectFeatures : public CMenuFramework
{
public:
	CMenuProjectFeatures() : CMenuFramework( "CMenuProjectFeatures" ), m_bGLActive( false ), m_bAnisotropyActive( false ) { }

private:
	void _Init() override;
	void Reload() override;
	void SaveAndPopMenu() override;
	void GetMSAA();
	void WriteMSAA();
	void GetAnisotropy();
	void WriteAnisotropy();
	void GetViewBobbing();
	void WriteViewBobbing();
	void WriteInteractionBrackets();

	bool m_bGLActive;
	bool m_bAnisotropyActive;

	CMenuSpinControl msaa;
	CMenuSpinControl anisotropy;
	CMenuCheckBox viewBobbing;
	CMenuCheckBox interactionBrackets;
	CMenuCheckBox npcRagdolls;
	CMenuCheckBox lowViolence;
	CMenuCheckBox stencilShadows;
};

void CMenuProjectFeatures::GetMSAA()
{
	int samples = (int)EngFuncs::GetCvarFloat( "gl_msaa_samples" );
	if( EngFuncs::GetCvarFloat( "gl_msaa" ) < 0.5f )
		samples = 0;

	int index = 0;
	for( int i = 0; i < V_ARRAYSIZE( s_MSAASamples ); i++ )
	{
		if( samples == s_MSAASamples[i] )
		{
			index = i;
			break;
		}
	}

	msaa.SetCurrentValue( (float)index );
}

void CMenuProjectFeatures::WriteMSAA()
{
	int index = bound( 0, (int)msaa.GetCurrentValue(), V_ARRAYSIZE( s_MSAASamples ) - 1 );
	int samples = s_MSAASamples[index];

	// Keep the window framebuffer and renderer off-screen MSAA switches in sync.
	EngFuncs::CvarSetValue( "gl_msaa", samples > 0 ? 1.0f : 0.0f );
	EngFuncs::CvarSetValue( "gl_msaa_samples", (float)samples );
}


void CMenuProjectFeatures::GetAnisotropy()
{
	const float maximum = EngFuncs::GetCvarFloat( "gl_max_anisotropy" );
	const float current = EngFuncs::GetCvarFloat( "gl_anisotropy" );
	int index = 0;

	for( int i = 0; i < s_AnisotropyModel.GetRows(); i++ )
	{
		if( current + 0.01f >= s_AnisotropyLevels[i] )
			index = i;
	}

	if( maximum < 2.0f )
		index = 0;

	anisotropy.SetCurrentValue( (float)index );
}

void CMenuProjectFeatures::WriteAnisotropy()
{
	if( !m_bAnisotropyActive )
		return;

	const int rows = s_AnisotropyModel.GetRows();
	const int index = bound( 0, (int)anisotropy.GetCurrentValue(), rows - 1 );
	EngFuncs::CvarSetValue( "gl_anisotropy", (float)s_AnisotropyLevels[index] );
}

void CMenuProjectFeatures::GetViewBobbing()
{
	// Treat the camera bob and both viewmodel motion components as one option.
	// If any component is enabled in an existing config, display the option as on.
	const bool enabled =
		EngFuncs::GetCvarFloat( "cl_viewbob" ) > 0.0f ||
		EngFuncs::GetCvarFloat( "cl_hl2_viewmodel_bob" ) > 0.0f ||
		EngFuncs::GetCvarFloat( "cl_hl2_viewmodel_lag" ) > 0.0f;

	viewBobbing.SetCvarValue( enabled ? 1.0f : 0.0f );
}

void CMenuProjectFeatures::WriteViewBobbing()
{
	// Keep the original implementation values fixed; the menu exposes only
	// a single on/off choice, not individual tuning controls.
	const float value = viewBobbing.CvarValue() > 0.5f ? 1.0f : 0.0f;

	EngFuncs::CvarSetValue( "cl_viewbob", value );
	EngFuncs::CvarSetValue( "cl_hl2_viewmodel_bob", value );
	EngFuncs::CvarSetValue( "cl_hl2_viewmodel_lag", value );
}

void CMenuProjectFeatures::WriteInteractionBrackets()
{
	// Preserve the established 0.5 scale; the option is only enabled/disabled.
	const float scale = interactionBrackets.CvarValue() > 0.5f ? 0.5f : 0.0f;
	EngFuncs::CvarSetValue( "sv_useable_bracket_scale", scale );
}

void CMenuProjectFeatures::SaveAndPopMenu()
{
	if( m_bGLActive )
		msaa.WriteCvar();
	if( m_bAnisotropyActive )
		anisotropy.WriteCvar();

	viewBobbing.WriteCvar();
	interactionBrackets.WriteCvar();
	npcRagdolls.WriteCvar();
	lowViolence.WriteCvar();
	stencilShadows.WriteCvar();

	CMenuFramework::SaveAndPopMenu();
}

void CMenuProjectFeatures::_Init()
{
	banner.SetPicture( ART_BANNER );

	msaa.szName = L( "Anti-aliasing" );
	msaa.szStatusText = L( "Applying changes recreates the video context" );
	msaa.Setup( &s_MSAAModeModel );
	msaa.SetRect( 360, 250, 300, 32 );
	msaa.SetCharSize( QM_SMALLFONT );
	msaa.onCvarGet = VoidCb( &CMenuProjectFeatures::GetMSAA );
	msaa.onCvarWrite = VoidCb( &CMenuProjectFeatures::WriteMSAA );


	anisotropy.szName = L( "Anisotropic filtering" );
	anisotropy.szStatusText = L( "Sharper textures on angled surfaces" );
	anisotropy.Setup( &s_AnisotropyModel );
	anisotropy.SetRect( 360, 320, 300, 32 );
	anisotropy.SetCharSize( QM_SMALLFONT );
	anisotropy.onCvarGet = VoidCb( &CMenuProjectFeatures::GetAnisotropy );
	anisotropy.onCvarWrite = VoidCb( &CMenuProjectFeatures::WriteAnisotropy );

	viewBobbing.szName = L( "View bobbing" );
	viewBobbing.szStatusText = L( "Enable or disable first-person camera and weapon movement" );
	viewBobbing.SetCoord( 360, 390 );
	viewBobbing.onCvarGet = VoidCb( &CMenuProjectFeatures::GetViewBobbing );
	viewBobbing.onCvarWrite = VoidCb( &CMenuProjectFeatures::WriteViewBobbing );

	interactionBrackets.szName = L( "PS2 interaction brackets" );
	interactionBrackets.szStatusText = L( "Enable or disable interaction brackets" );
	interactionBrackets.SetCoord( 360, 460 );
	interactionBrackets.onCvarWrite = VoidCb( &CMenuProjectFeatures::WriteInteractionBrackets );

	npcRagdolls.szName = L( "NPC articulated ragdolls" );
	npcRagdolls.szStatusText = L( "Use the custom Jolt-backed NPC ragdoll system" );
	npcRagdolls.SetCoord( 360, 530 );

	lowViolence.szName = L( "Low-violence ragdoll fading" );
	lowViolence.szStatusText = L( "Fade retired NPC ragdolls instead of leaving them visible" );
	lowViolence.SetCoord( 360, 600 );

	stencilShadows.szName = L( "Stencil shadows (Experimental)" );
	stencilShadows.szStatusText = L( "Enable the experimental projected studio shadow renderer" );
	stencilShadows.SetCoord( 360, 670 );

	AddItem( banner );
	AddButton( L( "Apply" ), nullptr, PC_OK, VoidCb( &CMenuProjectFeatures::SaveAndPopMenu ) );
	AddButton( L( "Cancel" ), nullptr, PC_CANCEL, VoidCb( &CMenuFramework::Hide ) );
	// Dynamic-text mode renders this label from szName instead of the button atlas.
	// Keep the status text null so it cannot overlap adjacent menu buttons.
	CMenuPicButton *postProcessing = AddButton( L( "Post-processing" ), nullptr,
		PC_VID_OPT, UI_PostProcessing_Menu, QMF_NOTIFY );
	if( postProcessing )
		postProcessing->SetHotkey( 'p' );

	// These items must belong to this window before LinkCvar() can invoke
	// parent-bound callbacks via UpdateCvar().
	AddItem( msaa );
	AddItem( anisotropy );
	AddItem( viewBobbing );
	AddItem( interactionBrackets );
	AddItem( npcRagdolls );
	AddItem( lowViolence );
	AddItem( stencilShadows );

	msaa.LinkCvar( "gl_msaa_samples", CMenuEditable::CVAR_VALUE );
	anisotropy.LinkCvar( "gl_anisotropy", CMenuEditable::CVAR_VALUE );
	viewBobbing.LinkCvar( "cl_viewbob" );
	interactionBrackets.LinkCvar( "sv_useable_bracket_scale" );
	npcRagdolls.LinkCvar( "sv_npc_vphysics" );
	lowViolence.LinkCvar( "sv_npc_vphysics_low_violence" );
	stencilShadows.LinkCvar( "r_shadows" );
}

void CMenuProjectFeatures::Reload()
{
	m_bGLActive = !strnicmp( EngFuncs::GetCvarString( "r_refdll_loaded" ), "gl", 2 );
	m_bAnisotropyActive = m_bGLActive && EngFuncs::GetCvarFloat( "gl_max_anisotropy" ) >= 2.0f;

	// Refresh the list after renderer initialization so only supported levels appear.
	anisotropy.Setup( &s_AnisotropyModel );

	msaa.SetGrayed( !m_bGLActive );
	msaa.SetInactive( !m_bGLActive );
	anisotropy.SetGrayed( !m_bAnisotropyActive );
	anisotropy.SetInactive( !m_bAnisotropyActive );

	CMenuFramework::Reload();
}

ADD_MENU3( menu_projectfeatures, CMenuProjectFeatures, UI_ProjectFeatures_Menu );

void UI_ProjectFeatures_Menu( void )
{
	menu_projectfeatures->banner.SetPicture( ART_BANNER );
	menu_projectfeatures->szName = L( "Advanced" );
	menu_projectfeatures->Show();
}

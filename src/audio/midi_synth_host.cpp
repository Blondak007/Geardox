/*
 * Geardox - MS-DOS PC/AT Emulator
 * Copyright (C) 2026  Ignacio Sanchez

 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see http://www.gnu.org/licenses/
 *
 */

#include "midi_synth_host.h"
#include "../media/media_file.h"

MidiSynthHost::MidiSynthHost()
{
    m_mt32_count = 0;
    m_mt32_index = -1;
    m_mt32_failed = false;
    m_soundfont_failed = false;
}

bool MidiSynthHost::ScanMT32(const std::vector<std::string>& folders, const std::string& game_dir)
{
    m_mt32_count = 0;
    m_mt32_index = -1;
    m_mt32_failed = false;
    m_mt32_folder.clear();
    m_mt32_fallback.clear();

    if (!MidiSynth::IsAvailable(GDOX_MIDI_ENGINE_MT32))
        return true;

    if (!game_dir.empty())
    {
        m_mt32_count = MidiSynth::ScanMT32ROMs(game_dir.c_str(), m_mt32_sets, MIDI_SYNTH_MT32_SETS);

        if (m_mt32_count > 0)
        {
            m_mt32_folder = game_dir;
            m_mt32_fallback = folders;
            return true;
        }
    }

    for (size_t i = 0; i < folders.size(); i++)
    {
        m_mt32_count = MidiSynth::ScanMT32ROMs(folders[i].c_str(), m_mt32_sets, MIDI_SYNTH_MT32_SETS);

        if (m_mt32_count > 0)
        {
            m_mt32_folder = folders[i];
            break;
        }
    }

    return game_dir.empty();
}

bool MidiSynthHost::FindSoundFont(const std::vector<std::string>& folders, const std::string& game_file)
{
    std::string path;

    for (size_t i = 0; MidiSynth::IsAvailable(GDOX_MIDI_ENGINE_SOUNDFONT) && (i < folders.size()) && path.empty(); i++)
        MidiSynth::FindSoundFont(folders[i].c_str(), path);

    return SetSoundFont(path, game_file);
}

bool MidiSynthHost::SetSoundFont(const std::string& path, const std::string& game_file)
{
    m_soundfont = MidiSynth::IsAvailable(GDOX_MIDI_ENGINE_SOUNDFONT) ? path : "";
    m_soundfont_failed = false;
    m_soundfont_fallback.clear();

    if (game_file.empty() || !MidiSynth::IsAvailable(GDOX_MIDI_ENGINE_SOUNDFONT))
        return true;

    u64 size = 0;
    s64 modified = 0;

    if (!MidiSynth::IsSoundFontFile(game_file.c_str()) || !MediaFile::GetFileInfo(game_file.c_str(), &size, &modified))
        return false;

    if (game_file != m_soundfont)
    {
        m_soundfont_fallback = m_soundfont;
        m_soundfont = game_file;
    }

    return true;
}

bool MidiSynthHost::IsAvailable(int engine) const
{
    switch (engine)
    {
        case GDOX_MIDI_ENGINE_MT32:
            return (m_mt32_count > 0) && !m_mt32_failed;
        case GDOX_MIDI_ENGINE_SOUNDFONT:
            return !m_soundfont.empty() && !m_soundfont_failed;
        default:
            return false;
    }
}

int MidiSynthHost::FindMT32(int model) const
{
    return MidiSynth::FindMT32ROMs(m_mt32_sets, m_mt32_count, model);
}

MidiSynthHost::MidiSynthHost_Open MidiSynthHost::OpenMT32(MidiSynth* synth, int index)
{
    m_mt32_index = index;

    if ((index < 0) || m_mt32_failed)
        return MIDI_SYNTH_HOST_NONE;

    if (synth->OpenMT32(m_mt32_sets[index]))
        return MIDI_SYNTH_HOST_OPENED;

    m_mt32_failed = true;
    return MIDI_SYNTH_HOST_FAILED;
}

MidiSynthHost::MidiSynthHost_Open MidiSynthHost::OpenSoundFont(MidiSynth* synth)
{
    if (!IsAvailable(GDOX_MIDI_ENGINE_SOUNDFONT))
        return MIDI_SYNTH_HOST_NONE;

    if (synth->OpenSoundFont(m_soundfont.c_str()))
        return MIDI_SYNTH_HOST_OPENED;

    m_soundfont_failed = true;
    return MIDI_SYNTH_HOST_FAILED;
}

void MidiSynthHost::UseFallback(int engine)
{
    if ((engine == GDOX_MIDI_ENGINE_MT32) && !m_mt32_fallback.empty())
    {
        std::vector<std::string> folders;
        folders.swap(m_mt32_fallback);
        ScanMT32(folders, "");
    }
    else if ((engine == GDOX_MIDI_ENGINE_SOUNDFONT) && !m_soundfont_fallback.empty())
    {
        m_soundfont.swap(m_soundfont_fallback);
        m_soundfont_fallback.clear();
        m_soundfont_failed = false;
    }
}

void MidiSynthHost::ForgetMT32()
{
    m_mt32_index = -1;
}

int MidiSynthHost::GetMT32Count() const
{
    return m_mt32_count;
}

int MidiSynthHost::GetMT32Index() const
{
    return m_mt32_index;
}

bool MidiSynthHost::HasMT32Failed() const
{
    return m_mt32_failed;
}

bool MidiSynthHost::HasSoundFontFailed() const
{
    return m_soundfont_failed;
}

const MidiSynth::MidiSynth_MT32_ROMs& MidiSynthHost::GetMT32(int index) const
{
    return m_mt32_sets[CLAMP(index, 0, MIDI_SYNTH_MT32_SETS - 1)];
}

const std::string& MidiSynthHost::GetMT32Folder() const
{
    return m_mt32_folder;
}

const std::string& MidiSynthHost::GetSoundFont() const
{
    return m_soundfont;
}

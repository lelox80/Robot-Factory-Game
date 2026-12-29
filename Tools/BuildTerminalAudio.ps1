# PowerShell 7, Microsoft Zira Desktop, Python 3 and NumPy.
# From the checkout run pwsh -NoProfile -File Tools/BuildTerminalAudio.ps1
$ErrorActionPreference = 'Stop'
$raw = Join-Path $PSScriptRoot '../../work/WorkshopTerminalAudio/raw'
New-Item -ItemType Directory -Force -Path $raw | Out-Null
Add-Type -AssemblyName System.Speech
$format = [System.Speech.AudioFormat.SpeechAudioFormatInfo]::new(
    24000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen,
    [System.Speech.AudioFormat.AudioChannel]::Mono)
function Write-TerminalSpeech {
    param([string]$Name, [int]$Rate, [string[]]$Lines)
    $voice = [System.Speech.Synthesis.SpeechSynthesizer]::new()
    try {
        $voice.SelectVoice('Microsoft Zira Desktop')
        $voice.Rate = $Rate
        $voice.Volume = 100
        for ($i = 0; $i -lt $Lines.Length; ++$i) {
            $voice.SetOutputToWaveFile((Join-Path $raw "$Name-$i.wav"), $format)
            $voice.Speak($Lines[$i])
            $voice.SetOutputToNull()
        }
    } finally { $voice.Dispose() }
}
Write-TerminalSpeech 'page' 0 @(
    'Dispatch, this is line three.',
    'Hold the belt.',
    'I can still hear someone in the inspection bay.'
)
Write-TerminalSpeech 'log' 0 @(
    'Night shift log.',
    'The line was empty at three twenty.',
    'The counter registered one more head at three twenty-one.'
)
python (Join-Path $PSScriptRoot 'TerminalAudioMix.py')
if ($LASTEXITCODE -ne 0) { throw 'Terminal audio mix failed.' }

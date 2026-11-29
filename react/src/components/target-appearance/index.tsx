import { useRef, useState } from 'react'
import { Check, LoaderCircle, Paintbrush, Plus, Trash2, X } from 'lucide-react'
import { Button } from '@/components/ui/button'
import { Input } from '@/components/ui/input'
import { Dialog, DialogContent, DialogDescription, DialogTitle } from '@/components/ui/dialog'
import { call, type TargetActionInfo, type TargetActionsPayload, type TargetAppearance } from '@/lib/bridge'
import { usePolling } from '@/lib/hooks'
import { useI18n } from '@/lib/i18n'

export function TargetAppearanceDialog() {
  const { value, error, refresh } = usePolling<TargetAppearance>('targeting.appearance', 250)
  const { value: actions } = usePolling<TargetActionsPayload>('targeting.actions', 5000)
  const [dismissed, setDismissed] = useState(0)
  const [closeError, setCloseError] = useState(false)
  const { t } = useI18n()
  const close = async () => {
    if (!value) return
    try {
      await call('targeting.appearance.close', { requestId: value.requestId })
      setDismissed(value.requestId)
      setCloseError(false)
      refresh()
    } catch {
      setCloseError(true)
    }
  }
  const open = Boolean(value?.requestId && value.requestId !== dismissed)
  return (
    <Dialog open={open} onOpenChange={(next) => { if (!next) void close() }}>
      <DialogContent showCloseButton={false} className="max-h-[85dvh] overflow-y-auto rounded-lg sm:max-w-lg motion-reduce:animate-none">
        <div className="flex items-start justify-between gap-4">
          <div className="min-w-0 space-y-2">
            <DialogTitle>{t('targeting.action.appearance')}</DialogTitle>
            <DialogDescription>{t('targeting.vehicle')} #{value?.modelId}</DialogDescription>
          </div>
          <Button variant="ghost" size="icon" aria-label={t('targeting.appearance.close')} onClick={() => void close()}>
            <X />
          </Button>
        </div>
        {value && open ? <Editor key={value.requestId} snapshot={value} actions={actions?.vehicle ?? []} refresh={refresh} /> : null}
        {error || closeError ? <p role="alert" className="text-sm text-destructive">{t('targeting.appearance.failed')}</p> : null}
      </DialogContent>
    </Dialog>
  )
}

function Editor({ snapshot, actions, refresh }: {
  snapshot: TargetAppearance
  actions: TargetActionInfo[]
  refresh: () => void
}) {
  const { t } = useI18n()
  const [colors, setColors] = useState(snapshot.colors.map(String))
  const [paintjob, setPaintjob] = useState(String(snapshot.paintjob))
  const [upgrade, setUpgrade] = useState('1000')
  const [waitingRevision, setWaitingRevision] = useState<number | null>(null)
  const [failed, setFailed] = useState(false)
  const sending = useRef(false)
  const pending = snapshot.result === 1 || (waitingRevision !== null && snapshot.revision <= waitingRevision)
  const action = (key: string) => actions.find((item) => item.labelKey === key && item.supported)
  const isInteger = (value: string, min: number, max: number) =>
    value.trim() !== '' && Number.isInteger(Number(value)) && Number(value) >= min && Number(value) <= max
  const submit = async (info: TargetActionInfo | undefined, value = 0, extra: Record<string, number> = {}) => {
    if (!info || pending || sending.current) return
    sending.current = true
    setWaitingRevision(snapshot.revision)
    setFailed(false)
    try {
      const result = await call<{ ok: boolean }>('targeting.appearance.apply', {
        requestId: snapshot.requestId,
        binding: { action: info.action, value, ...extra },
      })
      if (!result.ok) {
        setWaitingRevision(null)
        setFailed(true)
      }
    } catch {
      setWaitingRevision(null)
      setFailed(true)
    } finally {
      sending.current = false
      refresh()
    }
  }
  const colorAction = action('targeting.action.colors')
  const paintAction = action('targeting.action.paintjob')
  const upgradeAction = action('targeting.action.addUpgrade')
  const keys = ['primary', 'secondary', 'tertiary', 'quaternary']
  const validColors = colors.slice(0, snapshot.colorChannels).every((value) => isInteger(value, 0, 255))
  return (
    <div className="space-y-5">
      <fieldset disabled={pending} className="space-y-4 disabled:opacity-60">
        <div className="grid grid-cols-2 gap-3">
          {keys.slice(0, snapshot.colorChannels).map((key, index) => (
            <label key={key} className="min-w-0 space-y-2 text-sm">
              <span>{t(`targeting.parameter.${key}`)}</span>
              <Input type="number" name={`target-color-${key}`} min={0} max={255} step={1}
                value={colors[index]} aria-invalid={!isInteger(colors[index], 0, 255)}
                onChange={(event) => setColors((current) => current.map((value, i) => i === index ? event.target.value : value))} />
            </label>
          ))}
        </div>
        <Button disabled={!colorAction || !validColors} onClick={() => void submit(colorAction, Number(colors[0]), {
          secondary: Number(colors[1]), tertiary: Number(colors[2] ?? 0), quaternary: Number(colors[3] ?? 0),
        })}><Paintbrush />{t('targeting.action.colors')}</Button>
        {paintAction ? (
          <div className="space-y-3 border-t pt-4">
            <label className="block space-y-2 text-sm">
              <span>{t('targeting.action.paintjob')}</span>
              <Input type="number" name="target-paintjob" min={-1} max={2} step={1} value={paintjob}
                aria-invalid={!isInteger(paintjob, -1, 2)} onChange={(event) => setPaintjob(event.target.value)} />
            </label>
            <Button variant="outline" disabled={!isInteger(paintjob, -1, 2)}
              onClick={() => void submit(paintAction, Number(paintjob))}>
              <Paintbrush />{t('targeting.appearance.applyPaintjob')}
            </Button>
          </div>
        ) : null}
        {upgradeAction ? (
          <div className="space-y-3 border-t pt-4">
            <label className="block space-y-2 text-sm">
              <span>{t('targeting.appearance.upgrade')}</span>
              <Input type="number" name="target-upgrade" min={1000} max={1193} step={1} value={upgrade}
                aria-invalid={!isInteger(upgrade, 1000, 1193)} onChange={(event) => setUpgrade(event.target.value)} />
            </label>
            <Button variant="outline" disabled={!isInteger(upgrade, 1000, 1193)}
              onClick={() => void submit(upgradeAction, Number(upgrade))}>
              <Plus />{t('targeting.action.addUpgrade')}
            </Button>
            <p className="text-sm text-muted-foreground">{t('targeting.appearance.installed')}</p>
            <div className="flex flex-wrap gap-2">
              {snapshot.upgrades.map((model) => (
                <Button key={model} variant="outline"
                  aria-label={`${t('targeting.action.removeUpgrade')} #${model}`}
                  onClick={() => void submit(action('targeting.action.removeUpgrade'), model)}>
                  <Trash2 />#{model}
                </Button>
              ))}
            </div>
            <Button variant="outline" disabled={snapshot.upgrades.length === 0}
              onClick={() => void submit(action('targeting.action.removeAllUpgrades'))}>
              <Trash2 />{t('targeting.action.removeAllUpgrades')}
            </Button>
          </div>
        ) : null}
      </fieldset>
      <div role="status" aria-live="polite" className="flex min-h-5 items-center gap-2 text-sm">
        {failed || snapshot.result === 3 ? <span className="text-destructive">{t('targeting.appearance.failed')}</span>
          : pending ? <><LoaderCircle className="size-4 motion-safe:animate-spin" />{t('targeting.appearance.pending')}</>
            : snapshot.result === 2 ? <><Check className="size-4" />{t('targeting.appearance.applied')}</> : null}
      </div>
    </div>
  )
}

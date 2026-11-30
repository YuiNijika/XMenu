import { useCallback, useEffect, useState } from 'react'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { runAction } from '@/lib/actions'
import { call } from '@/lib/bridge'
import { useI18n } from '@/lib/i18n'
import { Field, ValueRow } from '@/vi/components'
import type { ViLocations, ViSavedLocation } from '@/vi/types'

type Props = {
  refresh: () => void
}

export function ViMapPage({ refresh }: Props) {
  const { t } = useI18n()
  const [name, setName] = useState('')
  const [items, setItems] = useState<ViSavedLocation[]>([])
  const [selected, setSelected] = useState(-1)

  const load = useCallback(async () => {
    const result = await call<ViLocations>('vi.map.locations').catch(() => null)
    const next = Array.isArray(result?.items) ? result.items : []
    setItems(next)
    setSelected((current) => {
      if (current >= 0 && next.some((item) => item.index === current)) return current
      return next.length > 0 ? next[0].index : -1
    })
  }, [])

  useEffect(() => {
    void load()
  }, [load])

  const save = async () => {
    const ok = await runAction('vi.map.save', { name })
    if (ok) {
      setName('')
      await load()
    }
  }

  const remove = async () => {
    const ok = await runAction('vi.map.delete', { index: selected })
    if (ok) await load()
  }

  const teleport = async () => {
    const ok = await runAction('vi.map.teleport', { index: selected })
    if (ok) refresh()
  }

  return (
    <div className="grid items-stretch gap-4 lg:grid-cols-2">
      <Card className="flex h-full flex-col">
        <CardHeader>
          <CardTitle>{t('vi.map.saveTitle')}</CardTitle>
          <CardDescription>{t('vi.map.saveHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-1 flex-col gap-3">
          <Field label={t('vi.map.name')} hint={t('vi.map.nameHint')}>
            <input
              value={name}
              onChange={(event) => setName(event.currentTarget.value)}
              placeholder={t('vi.map.namePlaceholder')}
              className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
            />
          </Field>
          <Button disabled={!name.trim()} onClick={() => void save()}>
            {t('vi.map.save')}
          </Button>
          <div className="mt-auto flex flex-col gap-2">
            <Button
              variant="outline"
              onClick={() => void runAction('vi.player.teleportWaypoint', { includeVehicle: true })}
            >
              {t('vi.map.teleportWaypoint')}
            </Button>
            <Button
              variant="outline"
              onClick={() => void runAction('vi.vehicle.teleportWaypoint', undefined, 'vi.vehicle.teleportWaypoint')}
            >
              {t('vi.map.teleportVehicleWaypoint')}
            </Button>
          </div>
        </CardContent>
      </Card>

      <Card className="flex h-full flex-col">
        <CardHeader>
          <CardTitle>{t('vi.map.listTitle')}</CardTitle>
          <CardDescription>{t('vi.map.listHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-1 flex-col gap-3">
          <div className="min-h-40 flex-1 overflow-auto rounded-xl border border-border/60">
            {items.length === 0 ? (
              <div className="px-4 py-6 text-center text-sm text-muted-foreground">
                {t('vi.map.empty')}
              </div>
            ) : (
              items.map((item) => (
                <button
                  key={`${item.index}-${item.name}`}
                  type="button"
                  onClick={() => setSelected(item.index)}
                  className={`flex w-full items-center justify-between gap-3 border-b border-border/40 px-4 py-2 text-left text-sm last:border-0 ${
                    selected === item.index ? 'bg-accent/60' : ''
                  }`}
                >
                  <span className="min-w-0 truncate">{item.name}</span>
                  <span className="shrink-0 font-mono text-[11px] text-muted-foreground">
                    {item.x.toFixed(1)}, {item.y.toFixed(1)}
                  </span>
                </button>
              ))
            )}
          </div>
          <ValueRow
            label={t('vi.map.selected')}
            value={
              items.find((item) => item.index === selected)?.name ??
              t('vi.common.unavailable')
            }
          />
          <div className="mt-auto flex flex-wrap gap-2">
            <Button disabled={selected < 0} onClick={() => void teleport()}>
              {t('vi.map.teleport')}
            </Button>
            <Button variant="outline" disabled={selected < 0} onClick={() => void remove()}>
              {t('vi.map.delete')}
            </Button>
            <Button variant="outline" onClick={() => void load()}>
              {t('vi.common.refresh')}
            </Button>
          </div>
        </CardContent>
      </Card>
    </div>
  )
}

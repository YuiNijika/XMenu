import { useEffect, useState } from 'react'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { Slider } from '@/components/ui/slider'
import { runAction } from '@/lib/actions'
import { useI18n } from '@/lib/i18n'
import { NumberField } from '@/vi/components'
import type { ViSnapshot } from '@/vi/types'

type Props = {
  snapshot: ViSnapshot | null
  refresh: () => void
}

export function ViProgressPage({ snapshot, refresh }: Props) {
  const { t } = useI18n()
  const progress = snapshot?.progress
  const [character, setCharacter] = useState(0)
  const [health, setHealth] = useState('50')
  const [stamina, setStamina] = useState('50')
  const [melee, setMelee] = useState('50')
  const [focus, setFocus] = useState('50')
  const [points, setPoints] = useState('50')
  const [criminal, setCriminal] = useState([0])

  useEffect(() => {
    setCriminal([0])
  }, [character])

  const applyAttributes = async () => {
    const ok = await runAction('vi.progress.attributes', {
      character,
      health: Number(health),
      stamina: Number(stamina),
      melee: Number(melee),
      focus: Number(focus),
    })
    if (ok) refresh()
  }

  const applyRelationship = async () => {
    const ok = await runAction('vi.progress.relationship', { points: Number(points) })
    if (ok) refresh()
  }

  const applyCriminal = async () => {
    const ok = await runAction('vi.progress.criminal', { character, level: criminal[0] })
    if (ok) refresh()
  }

  return (
    <div className="flex flex-col gap-4">
      <div className="flex flex-wrap items-center gap-3">
        <div className="flex items-center gap-1 rounded-lg border border-border/60 p-1">
          <Button
            variant={character === 0 ? 'default' : 'outline'}
            size="sm"
            className="border-0"
            onClick={() => setCharacter(0)}
          >
            {t('vi.progress.lucia')}
          </Button>
          <Button
            variant={character === 1 ? 'default' : 'outline'}
            size="sm"
            className="border-0"
            onClick={() => setCharacter(1)}
          >
            {t('vi.progress.jason')}
          </Button>
        </div>
        <span className="text-xs text-muted-foreground">
          {t('vi.progress.state')} · {t(`vi.progress.state.${progress?.state ?? 'idle'}`)}
        </span>
      </div>

      <div className="grid items-stretch gap-4 lg:grid-cols-3">
        <Card className="flex h-full flex-col">
          <CardHeader>
            <CardTitle>{t('vi.progress.attributes')}</CardTitle>
            <CardDescription>{t('vi.progress.attributesHint')}</CardDescription>
          </CardHeader>
          <CardContent className="flex flex-1 flex-col gap-3">
            <div className="grid gap-3 sm:grid-cols-2">
              <NumberField label={t('vi.progress.health')} value={health} onChange={setHealth} />
              <NumberField label={t('vi.progress.stamina')} value={stamina} onChange={setStamina} />
              <NumberField label={t('vi.progress.melee')} value={melee} onChange={setMelee} />
              <NumberField label={t('vi.progress.focus')} value={focus} onChange={setFocus} />
            </div>
            <Button
              className="mt-auto w-full"
              disabled={!progress?.attributesAvailable}
              onClick={() => void applyAttributes()}
            >
              {t('vi.progress.applyAttributes')}
            </Button>
          </CardContent>
        </Card>

        <Card className="flex h-full flex-col">
          <CardHeader>
            <CardTitle>{t('vi.progress.relationship')}</CardTitle>
            <CardDescription>{t('vi.progress.relationshipHint')}</CardDescription>
          </CardHeader>
          <CardContent className="flex flex-1 flex-col gap-3">
            <NumberField
              label={t('vi.progress.relationshipPoints')}
              value={points}
              onChange={setPoints}
              hint={t('vi.progress.relationshipRange')}
            />
            <Button
              className="mt-auto w-full"
              disabled={!progress?.relationshipAvailable}
              onClick={() => void applyRelationship()}
            >
              {t('vi.progress.applyRelationship')}
            </Button>
            {progress?.relationshipPending ? (
              <p className="text-xs text-muted-foreground">{t('vi.progress.pending')}</p>
            ) : null}
          </CardContent>
        </Card>

        <Card className="flex h-full flex-col">
          <CardHeader>
            <CardTitle>{t('vi.progress.criminal')}</CardTitle>
            <CardDescription>{t('vi.progress.criminalHint')}</CardDescription>
          </CardHeader>
          <CardContent className="flex flex-1 flex-col gap-3">
            <div className="flex items-center justify-between text-xs text-muted-foreground">
              <span>{t('vi.progress.criminalLevel')}</span>
              <span className="font-semibold text-foreground">{criminal[0]}</span>
            </div>
            <Slider
              value={criminal}
              min={0}
              max={3}
              step={1}
              onValueChange={(next) => setCriminal(Array.isArray(next) ? next : [next])}
            />
            <Button
              className="mt-auto w-full"
              disabled={!progress?.criminalAvailable || Boolean(progress?.criminalPending?.[character])}
              onClick={() => void applyCriminal()}
            >
              {t('vi.progress.applyCriminal')}
            </Button>
            {progress?.criminalPending?.[character] ? (
              <span className="text-xs text-muted-foreground">{t('vi.progress.pending')}</span>
            ) : null}
          </CardContent>
        </Card>
      </div>
    </div>
  )
}

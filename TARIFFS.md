# Stoen household tariffs

Each tariff sets when energy is cheaper. All hours are Polish time.

| Tariff | Idea | Cheaper hours | Tends to suit |
|---|---|---|---|
| **G11** | One price all day | None | Use spread evenly, or mostly in the daytime |
| **G12** | Day and night | 13:00–15:00 and 22:00–6:00, every day | Heating water, washing or charging at night or early afternoon |
| **G12w** | G12 with weekends ("w" for *weekend*) | 22:00–6:00, plus all day on Saturdays, Sundays and public holidays | Homes that use most at weekends |
| **G12as** | "Anti-smog", meant for electric heating | 22:00–6:00, every day | Homes adding a lot of new night use, such as a heat pump |
| **G12eko** | Recommended hours that change with the season | October to March: 22:00–6:00 and 11:00–13:00<br>April to September: 4:00–6:00 and 9:00–17:00 | Homes that can move use to midday in summer |

## Things to know

- **G12as:** the low night network rate applies only to energy above what you used
  in the same period of the year before you joined. For a new connection, that
  baseline is 0. The *G12as night zone per day* item in Zabbix shows all night
  use, so it can overstate the benefit.
- **G12eko:** available since 1 October 2026. It needs a remotely read meter and is
  billed monthly. You can go back to your previous tariff at no extra charge if
  your network charges went up.
- **G12w:** it has no cheaper 13:00–15:00 window on working days, unlike G12.
- **Meter clock:** Stoen also allows meter clocks that stay on winter time all
  year. With such a meter, the billed zones start one hour later by local time in
  summer.

More cheap hours do not always mean a lower bill, because the more expensive zone
usually costs more than G11. The Zabbix zone items show how your kWh would split
under each tariff. To compare costs, you also need the prices from your bill or
energy seller.

## Source

The hours and rules come from the
[Stoen Operator tariff of 25 February 2026](https://www.stoen.pl/files/2026-03/stoen-taryfa-dystrybucji-calosc-25.02.2026-v2.pdf)
(PDF, Polish), sections 2.1, 2.2.5 to 2.2.11, 2.3 and 3.1.26 to 3.1.29. Check them
when a new tariff comes out. The "Idea" and "Tends to suit" columns are a summary,
not part of the tariff.

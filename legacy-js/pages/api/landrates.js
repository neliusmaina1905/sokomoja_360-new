// pages/api/landrates.js

import dbConnect from '@/lib/db'
import LandRatePayment from '@/models/LandRatePayment'
import landRateFees from '@/data/landRateFees.json'

export default async function handler(req, res) {
  await dbConnect()

  if (req.method === 'POST') {
    try {
      const { county, constituency, ward, landUse, areaHectares } = req.body

      // 1) Validate required fields
      if (!county || !constituency || !ward) {
        return res.status(400).json({ error: 'Missing location fields' })
      }
      if (!landUse || areaHectares == null) {
        return res.status(400).json({ error: 'Missing land use or area' })
      }

      // 2) Look up the per‐ha rate from JSON
      const countyRates = landRateFees[county]
      if (!countyRates) {
        return res.status(400).json({ error: `No land rate schedule for county "${county}"` })
      }
      const ratePerHa = countyRates[landUse]
      if (typeof ratePerHa !== 'number') {
        return res.status(400).json({ error: `Land use "${landUse}" not valid for county "${county}"` })
      }

      // 3) Compute the fee on the server
      const areaFloat = parseFloat(areaHectares)
      if (isNaN(areaFloat) || areaFloat < 0) {
        return res.status(400).json({ error: 'Invalid area value' })
      }
      const computedFee = ratePerHa * areaFloat

      // 4) Create new LandRatePayment record
      const newPayment = await LandRatePayment.create({
        county,
        constituency,
        ward,
        plotNumber:      req.body.plotNumber || '',
        ownerName:       req.body.ownerName || '',
        landUse,
        areaHectares:    areaFloat,
        computedFee,
        paymentRef:      '',
        paidAt:          null,
        status:          'pending',
        createdBy:       null
      })

      return res.status(201).json({ success: true, id: newPayment._id })

    } catch (err) {
      console.error('Error creating LandRatePayment:', err)
      return res.status(500).json({ error: 'Server error while saving land rate payment' })
    }
  } else {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ error: `Method ${req.method} not allowed` })
  }
}

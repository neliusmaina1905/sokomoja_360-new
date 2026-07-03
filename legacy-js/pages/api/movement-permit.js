// pages/api/movement-permit.js

import dbConnect from '@/lib/db'
import MovementPermit from '@/models/MovementPermit'
import movementPermitFees from '@/data/movementPermitFees.json'

export default async function handler(req, res) {
  await dbConnect()

  if (req.method === 'POST') {
    try {
      const {
        county,
        constituency,
        ward,
        goodsType,
        quantity,
        origin,
        destination
      } = req.body

      // 1) Validate required fields
      if (!county || !constituency || !ward) {
        return res.status(400).json({ error: 'Missing location context' })
      }
      if (!goodsType) {
        return res.status(400).json({ error: 'Goods type is required' })
      }
      const qty = parseFloat(quantity)
      if (isNaN(qty) || qty <= 0) {
        return res.status(400).json({ error: 'Invalid quantity' })
      }
      if (!origin || !origin.trim()) {
        return res.status(400).json({ error: 'Origin is required' })
      }
      if (!destination || !destination.trim()) {
        return res.status(400).json({ error: 'Destination is required' })
      }

      // 2) Look up per‐unit rate
      const countyRates = movementPermitFees[county]
      if (!countyRates) {
        return res.status(400).json({ error: `No permit fee schedule for county "${county}"` })
      }
      const ratePerUnit = countyRates[goodsType]
      if (typeof ratePerUnit !== 'number') {
        return res.status(400).json({ error: `Goods type "${goodsType}" not valid for county "${county}"` })
      }

      // 3) Compute total fee
      const feeAmount = ratePerUnit * qty

      // 4) Create new MovementPermit document
      const newPermit = await MovementPermit.create({
        county,
        goodsType,
        quantity: qty,
        origin,
        destination,
        feeAmount,
        paymentRef: '',
        issuedAt: null,
        expiresAt: null,
        status: 'draft',
        createdBy: null  // attach actual user ID if you have authentication
      })

      return res.status(201).json({ success: true, id: newPermit._id })
    } catch (err) {
      console.error('Error creating MovementPermit:', err)
      return res.status(500).json({ error: 'Server error while creating movement permit' })
    }
  } else {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ error: `Method ${req.method} not allowed` })
  }
}

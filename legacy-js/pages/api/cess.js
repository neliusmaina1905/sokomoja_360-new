// pages/api/cess.js

import dbConnect from '@/lib/db'
import CessPayment from '@/models/CessPayment'
import cessFees from '@/data/cessFees.json'

export default async function handler(req, res) {
  await dbConnect()

  if (req.method === 'POST') {
    try {
      const { county, constituency, ward, cessType } = req.body

      // 1) Validate required fields
      if (!county || !constituency || !ward) {
        return res.status(400).json({ error: 'Missing location context' })
      }
      if (!cessType) {
        return res.status(400).json({ error: 'Cess type is required' })
      }

      // 2) Look up flat fee for selected county & type
      const countyRates = cessFees[county]
      if (!countyRates) {
        return res.status(400).json({ error: `No cess schedule for county "${county}"` })
      }
      const amount = countyRates[cessType]
      if (typeof amount !== 'number') {
        return res.status(400).json({ error: `Cess type "${cessType}" not valid for county "${county}"` })
      }

      // 3) Create new CessPayment document
      const newRecord = await CessPayment.create({
        county,
        cessType,
        amount,
        paymentRef: '',
        paidAt: null,
        status: 'pending',
        createdBy: null  // set actual user ID if authenticated
      })

      return res.status(201).json({ success: true, id: newRecord._id })
    } catch (err) {
      console.error('Error creating CessPayment:', err)
      return res.status(500).json({ error: 'Server error while creating cess payment' })
    }
  } else {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ error: `Method ${req.method} not allowed` })
  }
}
